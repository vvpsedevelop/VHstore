#include "vh/provider.h"

#include <assert.h>
#include <string.h>

int main(void) {
    vh_provider_info info;
    memset(&info, 0, sizeof(info));
    info.struct_size = (uint32_t)sizeof(info);

    assert(vh_provider_query(VH_PROVIDER_EXTERNAL_GOLDHEN, &info) == 0);
    assert(info.kind == VH_PROVIDER_EXTERNAL_GOLDHEN);
    assert(info.state == VH_PROVIDER_STATE_UNAVAILABLE);
    assert(info.firmware_supported == 0u);
    assert(strcmp(info.id, "external-goldhen") == 0);
    assert(strstr(info.detail, "not bundled") != 0);

    memset(&info, 0, sizeof(info));
    info.struct_size = (uint32_t)sizeof(info);
    assert(vh_provider_query(VH_PROVIDER_NATIVE_VH, &info) == 0);
    assert(info.state == VH_PROVIDER_STATE_UNAVAILABLE);

    assert(vh_provider_query(VH_PROVIDER_NONE, 0) == -1);
    assert(vh_provider_query((vh_provider_kind)99, &info) == -2);
    return 0;
}
