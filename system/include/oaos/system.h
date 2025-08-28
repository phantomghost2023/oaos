#pragma once

#include "oaos/common.h"

#ifdef __cplusplus
extern "C" {
#endif

// System service interfaces

// Service types
typedef enum {
    OAOS_SERVICE_PRIVACY_MANAGER = 1,
    OAOS_SERVICE_SECURITY_MANAGER = 2,
    OAOS_SERVICE_UPDATE_MANAGER = 3,
    OAOS_SERVICE_PACKAGE_MANAGER = 4,
    OAOS_SERVICE_HAL = 5
} oaos_service_type_t;

// Service handle
typedef struct oaos_service* oaos_service_handle_t;

// Service interface
typedef struct {
    oaos_result_t (*init)(void);
    oaos_result_t (*start)(void);
    oaos_result_t (*stop)(void);
    oaos_result_t (*cleanup)(void);
} oaos_service_interface_t;

// System service management
oaos_result_t oaos_system_init(void);
oaos_result_t oaos_system_start_service(oaos_service_type_t type);
oaos_result_t oaos_system_stop_service(oaos_service_type_t type);
oaos_service_handle_t oaos_system_get_service(oaos_service_type_t type);

#ifdef __cplusplus
}
#endif