/*
 * VH Torrent Resident Service — control-plane bootstrap.
 *
 * This PRX currently provides only a loopback health/status endpoint.
 * It does NOT download torrents yet. The BitTorrent worker is not linked.
 * Keep this limitation explicit until the engine is ported and validated.
 */
#include <Common.h>
#include <orbis/libkernel.h>
#include <stdint.h>

#define attr_public __attribute__((visibility("default")))
#define attr_module_hidden __attribute__((weak)) __attribute__((visibility("hidden")))
typedef int32_t s32;
typedef int64_t s64;
typedef uint32_t u32;
#define final_printf(...) klog(__VA_ARGS__)
#include <pthread.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

#define VH_SERVICE_PORT 18442
#define VH_REQUEST_MAX 1024

extern int vh_engine_start(void);
extern void vh_engine_stop(void);
extern const char *vh_engine_status_json(void);

attr_public const char *g_pluginName = "vh_torrent_service";
attr_public const char *g_pluginDesc = "VHstore resident torrent control plane";
attr_public const char *g_pluginAuth = "vvpsedevelop";
attr_public u32 g_pluginVersion = 0x00000100;

static pthread_t g_server_thread;
static volatile int g_running = 0;
static int g_listen_fd = -1;
static int g_thread_started = 0;

static void send_http(int fd, int status, const char *reason, const char *body)
{
    char response[4096];
    int body_len = (int)strlen(body);
    int n = snprintf(response, sizeof(response),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: application/json\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n"
        "Content-Length: %d\r\n\r\n%s",
        status, reason, body_len, body);
    if (n > 0 && n < (int)sizeof(response))
        (void)send(fd, response, (size_t)n, 0);
}

static void *server_main(void *unused)
{
    (void)unused;
    while (g_running) {
        struct sockaddr_in peer;
        socklen_t peer_len = sizeof(peer);
        int client = accept(g_listen_fd, (struct sockaddr *)&peer, &peer_len);
        if (client < 0) {
            if (!g_running) break;
            usleep(50000);
            continue;
        }

        /* Bind is loopback-only; still reject any non-loopback peer. */
        if (ntohl(peer.sin_addr.s_addr) != INADDR_LOOPBACK) {
            close(client);
            continue;
        }

        char request[VH_REQUEST_MAX];
        ssize_t got = recv(client, request, sizeof(request) - 1, 0);
        if (got > 0) {
            request[got] = '\0';
            if (strncmp(request, "GET /v1/status ", sizeof("GET /v1/status ") - 1) == 0) {
                const char *status = vh_engine_status_json();
                send_http(client, 200, "OK", status ? status :
                    "{\"service\":\"vh-torrent-resident\",\"state\":\"starting\",\"downloads_supported\":true}");
            } else if (strncmp(request, "GET /v1/health ", sizeof("GET /v1/health ") - 1) == 0) {
                send_http(client, 200, "OK", "{\"ok\":true}");
            } else {
                send_http(client, 404, "Not Found", "{\"error\":\"unknown_endpoint\"}");
            }
        }
        close(client);
    }
    return NULL;
}

void vh_notify(const char *message)
{
    OrbisNotificationRequest req;
    memset(&req, 0, sizeof(req));
    req.type = NotificationRequest;
    req.reqId = 0;
    req.priority = 0;
    req.msgId = 0;
    req.targetId = -1;
    req.userId = -1;
    req.useIconImageUri = 1;
    snprintf(req.iconUri, sizeof(req.iconUri), "cxml://psnotification/tex_icon_system");
    snprintf(req.message, sizeof(req.message), "VHstore: %s", message ? message : "Torrent event");
    (void)sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
}

attr_public s32 plugin_load(s32 argc, const char *argv[])
{
    (void)argc;
    (void)argv;
    final_printf("[VHstore] %s load\n", g_pluginName);

    if (g_running)
        return 0;

    g_listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (g_listen_fd < 0) {
        final_printf("[VHstore] socket failed\n");
        return -1;
    }

    int reuse = 1;
    (void)setsockopt(g_listen_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_len = sizeof(addr);
    addr.sin_family = AF_INET;
    addr.sin_port = htons(VH_SERVICE_PORT);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (bind(g_listen_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0 ||
        listen(g_listen_fd, 4) < 0) {
        final_printf("[VHstore] bind/listen failed\n");
        close(g_listen_fd);
        g_listen_fd = -1;
        return -1;
    }

    g_running = 1;
    int rc = pthread_create(&g_server_thread, NULL, server_main, NULL);
    if (rc != 0) {
        g_running = 0;
        close(g_listen_fd);
        g_listen_fd = -1;
        final_printf("[VHstore] pthread_create failed: %d\n", rc);
        return -1;
    }
    g_thread_started = 1;
    if (vh_engine_start() != 0)
        final_printf("[VHstore] resident worker start failed\n");
    final_printf("[VHstore] loopback control plane listening on 127.0.0.1:%d\n", VH_SERVICE_PORT);
    return 0;
}

attr_public s32 plugin_unload(s32 argc, const char *argv[])
{
    (void)argc;
    (void)argv;
    final_printf("[VHstore] %s unload\n", g_pluginName);

    vh_engine_stop();
    g_running = 0;
    if (g_listen_fd >= 0) {
        shutdown(g_listen_fd, SHUT_RDWR);
        close(g_listen_fd);
        g_listen_fd = -1;
    }
    if (g_thread_started) {
        (void)pthread_join(g_server_thread, NULL);
        g_thread_started = 0;
    }
    return 0;
}

s32 attr_module_hidden module_start(s64 argc, const void *args)
{
    (void)argc;
    (void)args;
    return 0;
}

s32 attr_module_hidden module_stop(s64 argc, const void *args)
{
    (void)argc;
    (void)args;
    return 0;
}
