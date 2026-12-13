#include "vh/provider.h"

#include <stddef.h>
#include <string.h>

static void copy_text(char *dst, size_t capacity, const char *src) {
    if (capacity == 0u) return;
    size_t i = 0u;
    while (i + 1u < capacity && src[i] != '\0') {
        dst[i] = src[i];
        ++i;
    }
    dst[i] = '\0';
}

int32_t vh_provider_query(vh_provider_kind kind, vh_provider_info *out_info) {
    if (out_info == NULL || out_info->struct_size < sizeof(vh_provider_info)) {
        return -1;
    }

    vh_provider_info info;
    memset(&info, 0, sizeof(info));
    info.struct_size = (uint32_t)sizeof(info);
    info.abi_major = VH_PROVIDER_ABI_MAJOR;
    info.abi_minor = VH_PROVIDER_ABI_MINOR;
    info.kind = kind;
    info.state = VH_PROVIDER_STATE_UNAVAILABLE;
    info.firmware_supported = 0u;

    switch (kind) {
        case VH_PROVIDER_NONE:
            copy_text(info.id, sizeof(info.id), "none");
            copy_text(info.detail, sizeof(info.detail), "No HEN provider selected");
            break;
        case VH_PROVIDER_EXTERNAL_GOLDHEN:
            copy_text(info.id, sizeof(info.id), "external-goldhen");
            copy_text(info.detail, sizeof(info.detail),
                      "External GoldHEN is not bundled; target firmware compatibility is unverified");
            break;
        case VH_PROVIDER_NATIVE_VH:
            copy_text(info.id, sizeof(info.id), "native-vh");
            copy_text(info.detail, sizeof(info.detail),
                      "Native VH provider is not implemented");
            break;
        default:
            return -2;
    }

    *out_info = info;
    return 0;
}
