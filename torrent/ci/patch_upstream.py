#!/usr/bin/env python3
"""Apply the VHstore security and packaging patch to the pinned upstream source."""
from pathlib import Path

p = Path("src/metainfo.cpp")
s = p.read_text(encoding="utf-8")

anchor = "namespace {\n"
helper = r'''namespace {

static void require_safe_path_component(const std::string& value) {
    if (value.empty() || value == "." || value == "..") {
        throw std::runtime_error("metainfo: unsafe path component");
    }
    for (unsigned char c : value) {
        if (c < 0x20 || c == 0x7f || c == '/' || c == '\\' || c == ':') {
            throw std::runtime_error("metainfo: unsafe path component");
        }
    }
}
'''
if "require_safe_path_component" not in s:
    if anchor not in s:
        raise SystemExit("patch failed: anonymous namespace anchor missing")
    s = s.replace(anchor, helper, 1)

old = '''            if (!comp.is_string())
                throw std::runtime_error("metainfo: path component is not a string");
            f.path.push_back(comp.as_string());'''
new = '''            if (!comp.is_string())
                throw std::runtime_error("metainfo: path component is not a string");
            require_safe_path_component(comp.as_string());
            f.path.push_back(comp.as_string());'''
if old in s:
    s = s.replace(old, new, 1)
elif new not in s:
    raise SystemExit("patch failed: file path parser pattern not found")

old = '''    m.name         = require_string(info, "name");
    m.piece_length = require_int(info, "piece length");'''
new = '''    m.name         = require_string(info, "name");
    require_safe_path_component(m.name);
    m.piece_length = require_int(info, "piece length");'''
if old in s:
    s = s.replace(old, new, 1)
elif new not in s:
    raise SystemExit("patch failed: torrent name pattern not found")

p.write_text(s, encoding="utf-8")
print("Applied path-component validation.")

makefile = Path("Makefile")
mk = makefile.read_text(encoding="utf-8")
old_assets = """$(PKG_ROOT)/sce_sys/param.sfo: assets/param.sfo
\t@mkdir -p $(PKG_ROOT)/sce_sys/about
\t@cp $< $@
\t@cp assets/icon0.png $(PKG_ROOT)/sce_sys/icon0.png 2>/dev/null || true
\t@cp $(OOSDK)/src/modules/right.sprx $(PKG_ROOT)/sce_sys/about/right.sprx 2>/dev/null || true
"""
new_assets = """$(PKG_ROOT)/sce_sys/param.sfo: assets/param.sfo
\t@mkdir -p $(PKG_ROOT)/sce_sys/about $(PKG_ROOT)/sce_module
\t@cp $< $@
\t@cp assets/icon0.png $(PKG_ROOT)/sce_sys/icon0.png 2>/dev/null || true
\t@cp $(OOSDK)/samples/piglet/sce_sys/about/right.sprx $(PKG_ROOT)/sce_sys/about/right.sprx
\t@cp $(OOSDK)/samples/piglet/sce_module/libc.prx $(PKG_ROOT)/sce_module/libc.prx
\t@cp $(OOSDK)/samples/piglet/sce_module/libSceFios2.prx $(PKG_ROOT)/sce_module/libSceFios2.prx
"""
if old_assets in mk:
    mk = mk.replace(old_assets, new_assets, 1)
elif new_assets not in mk:
    raise SystemExit("patch failed: Makefile asset recipe not found")

line = """\t@echo '\t\t<file targ_path="sce_sys/param.sfo" orig_path="pkg_root/sce_sys/param.sfo" />' >> $@
"""
entries = line + """\t@echo '\t\t<file targ_path="sce_sys/about/right.sprx" orig_path="pkg_root/sce_sys/about/right.sprx" />' >> $@
\t@echo '\t\t<file targ_path="sce_module/libc.prx" orig_path="pkg_root/sce_module/libc.prx" />' >> $@
\t@echo '\t\t<file targ_path="sce_module/libSceFios2.prx" orig_path="pkg_root/sce_module/libSceFios2.prx" />' >> $@
"""
if entries not in mk:
    if line not in mk:
        raise SystemExit("patch failed: GP4 file list insertion point not found")
    mk = mk.replace(line, entries, 1)

old_conditional = """\t@if [ -f "$(PKG_ROOT)/sce_sys/about/right.sprx" ]; then \\\n\t\techo '\t\t<file targ_path="sce_sys/about/right.sprx" orig_path="pkg_root/sce_sys/about/right.sprx" />' >> $@; \\\n\tfi\n"""
mk = mk.replace(old_conditional, "")

# The upstream Makefile contains literal tab characters inside these echo strings.
root_marker = "@echo '\t</rootdir>' >> $@"
root_entry = "@echo '\t<dir targ_name=\"sce_module\" />' >> $@\n\t" + root_marker
if root_entry not in mk:
    if root_marker not in mk:
        raise SystemExit("patch failed: GP4 rootdir closing marker not found")
    mk = mk.replace(root_marker, root_entry, 1)

makefile.write_text(mk, encoding="utf-8")

# Query one healthy HTTP tracker per BEP 12 tier and merge peer lists.
# A bounded tier count prevents hostile metainfo from creating unbounded work.
tracker = Path("src/tracker.cpp")
ts = tracker.read_text(encoding="utf-8")
old_block = """    std::string last_error;
    for (const std::string& url : urls) {
        try {
            TrackerResponse tr = announce_single_url(url, qs);
            if (tr.ok()) {
                return tr;
            }
            last_error = tr.failure;
        } catch (const std::exception& e) {
            last_error = e.what();
        }
    }

    throw std::runtime_error("tracker: all HTTP trackers failed (last error: " + last_error + ")");
"""
new_block = """    std::string last_error;
    TrackerResponse combined{};
    bool any_success = false;
    std::set<std::pair<uint32_t, uint16_t>> seen_peers;
    size_t queried = 0;

    // The primary announce URL is queried first. For announce-list, try
    // alternatives in tier order and retain the first healthy tracker per tier.
    std::vector<std::vector<std::string>> tiers;
    if (!metainfo.announce.empty()) tiers.push_back({metainfo.announce});
    for (const auto& tier : metainfo.announce_list) {
        std::vector<std::string> http_tier;
        for (const auto& url : tier) {
            if (url.rfind("http://", 0) == 0 &&
                std::find(http_tier.begin(), http_tier.end(), url) == http_tier.end()) {
                http_tier.push_back(url);
            }
        }
        if (!http_tier.empty()) tiers.push_back(std::move(http_tier));
    }

    for (const auto& tier : tiers) {
        if (queried >= 8) break;
        bool tier_succeeded = false;
        for (const auto& url : tier) {
            if (queried >= 8) break;
            if (url.rfind("http://", 0) != 0) continue;
            ++queried;
            try {
                TrackerResponse tr = announce_single_url(url, qs);
                if (!tr.ok()) {
                    last_error = tr.failure;
                    continue;
                }
                tier_succeeded = true;
                any_success = true;
                if (combined.interval <= 0 || tr.interval < combined.interval)
                    combined.interval = tr.interval;
                combined.complete = std::max(combined.complete, tr.complete);
                combined.incomplete = std::max(combined.incomplete, tr.incomplete);
                for (const auto& peer : tr.peers) {
                    if (seen_peers.emplace(peer.ip, peer.port).second)
                        combined.peers.push_back(peer);
                }
                break; // BEP 12: one successful tracker per tier is sufficient.
            } catch (const std::exception& e) {
                last_error = e.what();
            }
        }
        (void)tier_succeeded;
    }

    if (any_success) return combined;
    throw std::runtime_error("tracker: all HTTP trackers failed (last error: " + last_error + ")");
"""
if new_block not in ts:
    if old_block not in ts:
        raise SystemExit("patch failed: tracker announce fallback block not found")
    ts = ts.replace(old_block, new_block, 1)
    ts = ts.replace("#include <cstring>", "#include <cstring>\n#include <algorithm>\n#include <set>", 1)
    tracker.write_text(ts, encoding="utf-8")
    print("Applied bounded BEP 12 tracker-tier aggregation.")
elif old_block not in ts:
    print("BEP 12 tracker-tier aggregation already applied.")
else:
    raise SystemExit("patch failed: unexpected tracker patch state")


# Explicitly recognize .pkg payloads inside torrents. BitTorrent transfers
# arbitrary payload files already; this adds clear PS4 UI feedback without
# treating a PKG as torrent metadata or installing it automatically.
main_cpp = Path("src/main.cpp")
main_src = main_cpp.read_text(encoding="utf-8")
include_anchor = '#include <chrono>\n'
if '#include <cctype>' not in main_src:
    if include_anchor not in main_src:
        raise SystemExit("patch failed: main.cpp include insertion point missing")
    main_src = main_src.replace(include_anchor, include_anchor + '#include <cctype>\n', 1)

helper_anchor = 'static void wait_for_exit_button() {'
helper = r'''static bool is_pkg_payload(const bt::Metainfo& meta) {
    auto has_pkg_suffix = [](const std::string& value) {
        static constexpr char suffix[] = ".pkg";
        if (value.size() < sizeof(suffix) - 1) return false;
        const size_t offset = value.size() - (sizeof(suffix) - 1);
        for (size_t i = 0; i < sizeof(suffix) - 1; ++i) {
            if (std::tolower(static_cast<unsigned char>(value[offset + i])) != suffix[i])
                return false;
        }
        return true;
    };

    if (meta.is_single_file()) return has_pkg_suffix(meta.name);
    for (const auto& file : meta.files) {
        if (!file.path.empty() && has_pkg_suffix(file.path.back())) return true;
    }
    return false;
}

'''
if "static bool is_pkg_payload" not in main_src:
    if helper_anchor not in main_src:
        raise SystemExit("patch failed: main.cpp helper insertion point missing")
    main_src = main_src.replace(helper_anchor, helper + helper_anchor, 1)

old_meta = '    const bt::Metainfo& meta = session->metainfo();'
new_meta = old_meta + '\n    const bool pkg_payload = is_pkg_payload(meta);'
if old_meta in main_src:
    main_src = main_src.replace(old_meta, new_meta, 1)
elif new_meta not in main_src:
    raise SystemExit("patch failed: main.cpp metainfo insertion point missing")

old_notify = '    bt::ui::notify("Starting: " + meta.name);'
new_notify = '    bt::ui::notify(pkg_payload ? "PKG payload found: " + meta.name : "Starting: " + meta.name);'
if old_notify in main_src:
    main_src = main_src.replace(old_notify, new_notify, 1)
elif new_notify not in main_src:
    raise SystemExit("patch failed: main.cpp start notification pattern missing")

old_complete = '''    if (session->is_complete()) {
        bt::ui::render_complete(meta.name, meta.total_length, elapsed_s, download_dir);
    } else {
'''
new_complete = '''    if (session->is_complete()) {
        bt::ui::render_complete(meta.name, meta.total_length, elapsed_s, download_dir);
        if (pkg_payload) {
            bt::ui::notify("PKG download complete. Review and install manually.");
        }
    } else {
'''
if old_complete in main_src:
    main_src = main_src.replace(old_complete, new_complete, 1)
elif new_complete not in main_src:
    raise SystemExit("patch failed: main.cpp completion pattern missing")

old_empty = '''    if (torrent_path.empty()) {
        bt::ui::render_error(
            "No .torrent file found!\\n\\n"
            "Place a .torrent file in one of these paths:\\n"
            "  - /data/pkg/torrents/   (via FTP)\\n"
            "  - /mnt/usb0/            (USB drive root)\\n"
            "  - /mnt/usb0/torrents/   (USB drive folder)\\n\\n"
            "Note: /data/pkg/torrents has been created automatically."
        );
        wait_for_exit_button();
        bt::ui::shutdown_system_services();
        return 1;
    }
'''
new_empty = '''    // Persistent library screen: empty library is not a fatal error.
    // Transfer a .torrent through GoldHEN FTP or USB, then press X to rescan.
    while (torrent_path.empty()) {
        bt::ui::render_status(
            "VHstore - Torrent Library",
            "Library is empty.\\n\\n"
            "Add a .torrent file using GoldHEN FTP or USB.\\n"
            "FTP folder: /data/pkg/torrents/\\n"
            "USB: /mnt/usb0/ or /mnt/usb0/torrents/\\n\\n"
            "Press [X] to start downloading.\\n"
            "Press [O] to refresh the library."
        );
        sceKernelUsleep(150'000);
        if (bt::ui::check_confirm_button() || bt::ui::check_cancel_button()) {
            sceKernelUsleep(250'000);
            torrent_path = find_first_torrent();
        }
    }
'''
if old_empty not in main_src:
    if 'Persistent library screen: empty library is not a fatal error.' not in main_src:
        raise SystemExit("patch failed: empty-library startup block not found")
else:
    main_src = main_src.replace(old_empty, new_empty, 1)

if 'Press [X] to start downloading.' not in main_src:
    raise SystemExit("patch failed: persistent library screen insertion failed")

main_cpp.write_text(main_src, encoding="utf-8")
print("Added explicit .pkg payload detection and safe completion notification.")

print("Bundled required OpenOrbis runtime PRXs and updated GP4 package layout.")
