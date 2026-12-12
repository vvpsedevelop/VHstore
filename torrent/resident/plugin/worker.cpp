/*
 * VHstore resident BitTorrent worker.
 * Uses the upstream PS4 Torrent engine; queue entries are .torrent files
 * discovered in the same storage locations used by VHstore.
 */
#include "session.hpp"

#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <atomic>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

extern "C" void vh_notify(const char *message);

namespace {
const char *kTorrentDirs[] = {
    "/data/pkg/torrents", "/data/torrents",
    "/mnt/usb0/torrents", "/mnt/usb0",
    "/mnt/usb1/torrents", "/mnt/usb1"
};
const char *kDownloadDir = "/data/pkg/downloads";
const char *kStateDir = "/data/pkg/vhstore";
const char *kQueueFile = "/data/pkg/vhstore/queue.txt";
const char *kCompletedFile = "/data/pkg/vhstore/completed.txt";
const char *kStatusFile = "/data/pkg/vhstore/status.json";
const size_t kMaxQueueItems = 128;

std::atomic<bool> g_stop{false};
std::thread g_worker;
std::mutex g_state_mutex;
std::mutex g_session_mutex;
bt::Session *g_active_session = nullptr;
std::string g_status = "{\"service\":\"vh-torrent-resident\",\"state\":\"starting\",\"engine\":\"ps4-torrent-session\",\"downloads_supported\":true}";
int g_last_milestone = 0;

std::string json_escape(const std::string& in) {
    std::string out;
    out.reserve(in.size() + 8);
    for (unsigned char c : in) {
        if (c == '"' || c == '\\') { out += '\\'; out += static_cast<char>(c); }
        else if (c >= 0x20) out += static_cast<char>(c);
    }
    return out;
}

void publish_status(const std::string& state, const std::string& name,
                    double pct, long long done, long long total,
                    double speed, int peers, size_t queued,
                    const std::string& error = "") {
    char buf[2048];
    const std::string safe_name = json_escape(name);
    const std::string safe_error = json_escape(error);
    std::snprintf(buf, sizeof(buf),
        "{\"service\":\"vh-torrent-resident\",\"state\":\"%s\","
        "\"engine\":\"ps4-torrent-session\",\"downloads_supported\":true,"
        "\"name\":\"%s\",\"progress\":%.2f,\"bytes_done\":%lld,"
        "\"bytes_total\":%lld,\"speed_bps\":%.0f,\"peers\":%d,"
        "\"queue_count\":%u,\"error\":\"%s\"}",
        state.c_str(), safe_name.c_str(), pct, done, total, speed, peers,
        static_cast<unsigned>(queued), safe_error.c_str());
    {
        std::lock_guard<std::mutex> lock(g_state_mutex);
        g_status = buf;
    }
    int fd = ::open(kStatusFile, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd >= 0) {
        const size_t n = std::strlen(buf);
        (void)::write(fd, buf, n);
        (void)::write(fd, "\n", 1);
        ::fsync(fd);
        ::close(fd);
    }
}

bool has_suffix(const std::string& s, const char *suffix) {
    const size_t n = std::strlen(suffix);
    return s.size() > n && s.compare(s.size() - n, n, suffix) == 0;
}

std::vector<std::string> scan_queue() {
    std::vector<std::string> files;
    // Restore previously queued paths first; disconnected USB jobs remain queued.
    {
        std::ifstream saved(kQueueFile);
        std::string line;
        while (files.size() < kMaxQueueItems && std::getline(saved, line))
            if (!line.empty()) files.push_back(line);
    }
    for (const char *base : kTorrentDirs) {
        if (files.size() >= kMaxQueueItems) break;
        DIR *dir = ::opendir(base);
        if (!dir) continue;
        struct dirent *entry;
        while (files.size() < kMaxQueueItems && (entry = ::readdir(dir)) != nullptr) {
            std::string name(entry->d_name);
            if (name == "." || name == ".." || !has_suffix(name, ".torrent")) continue;
            std::string path = std::string(base) + "/" + name;
            struct stat st{};
            if (::stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode))
                files.push_back(path);
        }
        ::closedir(dir);
    }
    std::sort(files.begin(), files.end());
    files.erase(std::unique(files.begin(), files.end()), files.end());
    return files;
}

std::vector<std::string> read_completed() {
    std::vector<std::string> done;
    std::ifstream in(kCompletedFile);
    std::string line;
    while (std::getline(in, line)) if (!line.empty()) done.push_back(line);
    return done;
}

void append_completed(const std::string& path) {
    std::ofstream out(kCompletedFile, std::ios::app);
    if (out) out << path << "\n";
}

void save_queue(const std::vector<std::string>& queue) {
    const std::string temp = std::string(kQueueFile) + ".tmp";
    std::ofstream out(temp.c_str(), std::ios::trunc);
    if (!out) return;
    for (const auto& item : queue) out << item << "\n";
    out.flush();
    out.close();
    (void)::rename(temp.c_str(), kQueueFile);
}

void worker_main() {
    ::mkdir("/data/pkg", 0755);
    ::mkdir("/data/pkg/torrents", 0755);
    ::mkdir(kDownloadDir, 0755);
    ::mkdir(kStateDir, 0755);
    publish_status("idle", "", 0, 0, 0, 0, 0, 0);

    while (!g_stop.load()) {
        std::vector<std::string> queue = scan_queue();
        save_queue(queue);
        const std::vector<std::string> completed = read_completed();
        size_t remaining = 0;
        for (const auto& item : queue)
            if (std::find(completed.begin(), completed.end(), item) == completed.end()) ++remaining;

        bool processed = false;
        for (const auto& torrent : queue) {
            if (g_stop.load()) break;
            if (std::find(completed.begin(), completed.end(), torrent) != completed.end()) continue;
            struct stat torrent_stat{};
            if (::stat(torrent.c_str(), &torrent_stat) != 0 || !S_ISREG(torrent_stat.st_mode)) continue;
            processed = true;
            g_last_milestone = 0;
            publish_status("loading", torrent, 0, 0, 0, 0, 0, remaining);
            vh_notify("VHstore: loading torrent");

            try {
                bt::Session session(torrent, kDownloadDir);
                const std::string name = session.metainfo().name;
                const long long total = session.metainfo().total_length;
                {
                    std::lock_guard<std::mutex> lock(g_session_mutex);
                    g_active_session = &session;
                }
                session.set_progress_callback([&](const bt::ProgressInfo& p) {
                    publish_status("downloading", name, p.pct, p.bytes_done,
                                   p.bytes_total, p.speed_bps, p.peers_active,
                                   remaining);
                    const int milestone = static_cast<int>(p.pct) / 25 * 25;
                    if (milestone >= 25 && milestone < 100 && milestone > g_last_milestone) {
                        g_last_milestone = milestone;
                        char note[192];
                        std::snprintf(note, sizeof(note), "VHstore: %.0f%% — %s",
                                      static_cast<double>(milestone), name.c_str());
                        vh_notify(note);
                    }
                });
                session.start();
                {
                    std::lock_guard<std::mutex> lock(g_session_mutex);
                    g_active_session = nullptr;
                }
                if (session.is_complete()) {
                    append_completed(torrent);
                    publish_status("complete", name, 100, total, total, 0, 0,
                                   remaining > 0 ? remaining - 1 : 0);
                    vh_notify("VHstore: download complete");
                } else if (!g_stop.load()) {
                    publish_status("paused", name, 0, 0, total, 0, 0, remaining,
                                   "session stopped before completion");
                }
            } catch (const std::exception& e) {
                {
                    std::lock_guard<std::mutex> lock(g_session_mutex);
                    g_active_session = nullptr;
                }
                publish_status("error", torrent, 0, 0, 0, 0, 0, remaining, e.what());
                vh_notify("VHstore: torrent error; see status");
            }
            if (g_stop.load()) break;
        }
        if (!processed) publish_status(remaining ? "waiting-storage" : "idle", "", 0, 0, 0, 0, 0, remaining);
        for (int i = 0; i < 20 && !g_stop.load(); ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    publish_status("stopped", "", 0, 0, 0, 0, 0, 0);
}
} // namespace

extern "C" int vh_engine_start(void) {
    if (g_worker.joinable()) return 0;
    g_stop.store(false);
    try {
        g_worker = std::thread(worker_main);
        return 0;
    } catch (...) {
        return -1;
    }
}

extern "C" void vh_engine_stop(void) {
    g_stop.store(true);
    {
        std::lock_guard<std::mutex> lock(g_session_mutex);
        if (g_active_session) g_active_session->stop();
    }
    if (g_worker.joinable()) g_worker.join();
}

extern "C" const char *vh_engine_status_json(void) {
    static std::string snapshot;
    std::lock_guard<std::mutex> lock(g_state_mutex);
    snapshot = g_status;
    return snapshot.c_str();
}
