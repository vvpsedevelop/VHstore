#ifndef VH_PROVIDER_H
#define VH_PROVIDER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VH_PROVIDER_ABI_MAJOR 1u
#define VH_PROVIDER_ABI_MINOR 0u

typedef enum vh_provider_kind {
    VH_PROVIDER_NONE = 0,
    VH_PROVIDER_EXTERNAL_GOLDHEN = 1,
    VH_PROVIDER_NATIVE_VH = 2
} vh_provider_kind;

typedef enum vh_provider_state {
    VH_PROVIDER_STATE_UNAVAILABLE = 0,
    VH_PROVIDER_STATE_DETECTED = 1,
    VH_PROVIDER_STATE_READY = 2
} vh_provider_state;

typedef struct vh_provider_info {
    uint32_t struct_size;
    uint32_t abi_major;
    uint32_t abi_minor;
    vh_provider_kind kind;
    vh_provider_state state;
    uint32_t firmware_supported;
    char id[32];
    char detail[128];
} vh_provider_info;

/*
 * Provider discovery only. This interface does not load, execute, patch,
 * install, or modify any external HEN. External providers remain unavailable
 * until their firmware compatibility and integration contract are verified.
 */
int32_t vh_provider_query(vh_provider_kind kind, vh_provider_info *out_info);

#ifdef __cplusplus
}
#endif

#endif
