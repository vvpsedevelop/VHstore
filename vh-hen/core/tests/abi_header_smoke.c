#include "vh/vh_abi.h"

#include <stddef.h>

_Static_assert(VH_ABI_MAJOR == 1u, "unexpected VH ABI major");
_Static_assert(sizeof(((vh_module_info*)0)->id) == VH_ABI_ID_MAX + 1u,
               "module identifier storage size mismatch");
_Static_assert(offsetof(vh_host_api, abi) == 0u,
               "host API version must be the first field");

int main(void) {
    vh_abi_version version = {VH_ABI_MAJOR, VH_ABI_MINOR, sizeof(vh_abi_version)};
    vh_module_info info = {0};
    info.abi = version;
    return (info.abi.major == VH_ABI_MAJOR) ? 0 : 1;
}
