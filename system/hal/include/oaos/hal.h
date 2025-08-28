#pragma once

#include "oaos/common.h"

#ifdef __cplusplus
extern "C" {
#endif

// Hardware Abstraction Layer for Open Android OS

// HAL module types
typedef enum {
    OAOS_HAL_CAMERA = 1,
    OAOS_HAL_AUDIO = 2,
    OAOS_HAL_DISPLAY = 3,
    OAOS_HAL_SENSORS = 4,
    OAOS_HAL_POWER = 5,
    OAOS_HAL_CONNECTIVITY = 6,
    OAOS_HAL_INPUT = 7
} oaos_hal_module_type_t;

// HAL module handle
typedef struct oaos_hal_module* oaos_hal_module_handle_t;

// HAL device handle
typedef struct oaos_hal_device* oaos_hal_device_handle_t;

// HAL module interface
typedef struct {
    oaos_hal_module_type_t type;
    const char* name;
    const char* version;
    
    // Module lifecycle
    oaos_result_t (*init)(void);
    oaos_result_t (*cleanup)(void);
    
    // Device management
    oaos_result_t (*enumerate_devices)(oaos_hal_device_handle_t** devices, size_t* count);
    oaos_result_t (*open_device)(const char* device_id, oaos_hal_device_handle_t* device);
    oaos_result_t (*close_device)(oaos_hal_device_handle_t device);
} oaos_hal_module_interface_t;

// HAL device interface
typedef struct {
    const char* device_id;
    const char* name;
    oaos_hal_module_type_t module_type;
    
    // Device operations
    oaos_result_t (*start)(oaos_hal_device_handle_t device);
    oaos_result_t (*stop)(oaos_hal_device_handle_t device);
    oaos_result_t (*configure)(oaos_hal_device_handle_t device, const void* config);
    oaos_result_t (*get_status)(oaos_hal_device_handle_t device, void* status);
} oaos_hal_device_interface_t;

// HAL system management
oaos_result_t oaos_hal_init(void);
oaos_result_t oaos_hal_cleanup(void);
oaos_result_t oaos_hal_register_module(const oaos_hal_module_interface_t* module);
oaos_result_t oaos_hal_unregister_module(oaos_hal_module_type_t type);
oaos_hal_module_handle_t oaos_hal_get_module(oaos_hal_module_type_t type);

// Power management integration
typedef struct {
    unsigned int battery_level;     // 0-100
    bool is_charging;
    bool low_power_mode;
    unsigned int estimated_runtime; // minutes
} oaos_hal_power_status_t;

oaos_result_t oaos_hal_get_power_status(oaos_hal_power_status_t* status);
oaos_result_t oaos_hal_set_power_mode(bool low_power_mode);

#ifdef __cplusplus
}
#endif