#include "vh/service_control_c.h"
#include <assert.h>
#include <string.h>
extern void *vh_test_create_manager(void);
extern void vh_test_destroy_manager(void *manager);
int main(void) {
    void *manager = vh_test_create_manager();
    assert(manager != 0);
    vh_service_control_response response;
    memset(&response, 0, sizeof(response));
    assert(vh_service_control_execute(manager, VH_SERVICE_OP_INSPECT, "network", &response) == VH_SERVICE_RESULT_OK);
    assert(response.has_info == 1U && response.info.state == VH_SERVICE_STATE_REGISTERED);
    assert(strcmp(response.info.name, "network") == 0);
    assert(vh_service_control_execute(manager, VH_SERVICE_OP_START, "network", &response) == VH_SERVICE_RESULT_OK);
    assert(response.info.state == VH_SERVICE_STATE_RUNNING);
    assert(vh_service_control_execute(manager, VH_SERVICE_OP_STOP, "network", &response) == VH_SERVICE_RESULT_OK);
    assert(response.info.state == VH_SERVICE_STATE_STOPPED);
    assert(vh_service_control_execute(manager, VH_SERVICE_OP_INSPECT, "missing", &response) == VH_SERVICE_RESULT_NOT_FOUND);
    assert(response.has_info == 0U);
    assert(vh_service_control_execute(manager, (vh_service_operation)99, "network", &response) == VH_SERVICE_RESULT_INVALID_ARGUMENT);
    assert(vh_service_control_execute(manager, VH_SERVICE_OP_INSPECT, "", &response) == VH_SERVICE_RESULT_INVALID_ARGUMENT);
    assert(vh_service_control_execute(manager, VH_SERVICE_OP_INSPECT, "network", 0) == VH_SERVICE_RESULT_INVALID_ARGUMENT);
    assert(vh_service_control_execute(0, VH_SERVICE_OP_INSPECT, "network", &response) == VH_SERVICE_RESULT_INVALID_ARGUMENT);
    vh_test_destroy_manager(manager);
    return 0;
}
