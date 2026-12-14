#ifndef VH_SERVICE_CONTROL_C_H
#define VH_SERVICE_CONTROL_C_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define VH_SERVICE_CONTROL_NAME_CAPACITY 24U
typedef enum vh_service_operation { VH_SERVICE_OP_START=0, VH_SERVICE_OP_STOP=1, VH_SERVICE_OP_RESTART=2, VH_SERVICE_OP_INSPECT=3 } vh_service_operation;
typedef enum vh_service_result { VH_SERVICE_RESULT_OK=0, VH_SERVICE_RESULT_INVALID_ARGUMENT=1, VH_SERVICE_RESULT_DUPLICATE_NAME=2, VH_SERVICE_RESULT_CAPACITY_EXCEEDED=3, VH_SERVICE_RESULT_START_FAILED=4, VH_SERVICE_RESULT_NOT_FOUND=5 } vh_service_result;
typedef enum vh_service_state { VH_SERVICE_STATE_EMPTY=0, VH_SERVICE_STATE_REGISTERED=1, VH_SERVICE_STATE_RUNNING=2, VH_SERVICE_STATE_STOPPED=3, VH_SERVICE_STATE_FAILED=4 } vh_service_state;
typedef struct vh_service_control_info { char name[VH_SERVICE_CONTROL_NAME_CAPACITY]; vh_service_state state; } vh_service_control_info;
typedef struct vh_service_control_response { vh_service_operation operation; vh_service_result result; vh_service_control_info info; uint8_t has_info; } vh_service_control_response;
/* manager is a pointer to a live vh::ServiceManager. Caller owns it and serializes calls. */
vh_service_result vh_service_control_execute(void *manager, vh_service_operation operation, const char *service_name, vh_service_control_response *response);
#ifdef __cplusplus
}
#endif
#endif
