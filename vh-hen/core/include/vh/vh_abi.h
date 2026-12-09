#ifndef VH_ABI_H
#define VH_ABI_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VH_ABI_MAJOR 1u
#define VH_ABI_MINOR 0u
#define VH_ABI_ID_MAX 48u

typedef enum vh_status {
    VH_STATUS_OK = 0,
    VH_STATUS_INVALID_ARGUMENT = 1,
    VH_STATUS_UNSUPPORTED_ABI = 2,
    VH_STATUS_PERMISSION_DENIED = 3,
    VH_STATUS_NOT_READY = 4,
    VH_STATUS_INTERNAL_ERROR = 5
} vh_status;

typedef enum vh_capability {
    VH_CAP_READ_ONLY_DIAGNOSTICS = 1u << 0,
    VH_CAP_NETWORK_SERVICE = 1u << 1,
    VH_CAP_PERSISTENT_STORAGE_WRITE = 1u << 2,
    VH_CAP_KERNEL_ACCESS = 1u << 3,
    VH_CAP_PLUGIN_MANAGEMENT = 1u << 4
} vh_capability;

typedef struct vh_abi_version {
    uint32_t major;
    uint32_t minor;
    uint32_t struct_size;
} vh_abi_version;

/* Host callbacks are deliberately narrow. A host implementation must enforce
 * feature policy and user consent on every call; a module's requested
 * capabilities are not authorization. */
typedef struct vh_host_api {
    vh_abi_version abi;
    void* context;
    vh_status (*log_message)(void* context, uint32_t level,
                             const char* message, uint32_t message_length);
    vh_status (*query_firmware)(void* context, uint32_t* major,
                                uint32_t* minor);
    vh_status (*request_stop)(void* context);
} vh_host_api;

typedef struct vh_module_info {
    vh_abi_version abi;
    char id[VH_ABI_ID_MAX + 1u];
    uint32_t requested_capabilities;
    uint32_t flags;
} vh_module_info;

/* This header defines a future boundary only. The repository does not provide
 * a loader, module entrypoint invocation, or PS4 runtime implementation. */
typedef vh_status (*vh_module_query_fn)(vh_module_info* out_info);
typedef vh_status (*vh_module_start_fn)(const vh_host_api* host_api);
typedef vh_status (*vh_module_stop_fn)(void);

#ifdef __cplusplus
}
#endif

#endif
