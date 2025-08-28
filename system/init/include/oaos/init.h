#pragma once

#include "oaos/common.h"

#ifdef __cplusplus
extern "C" {
#endif

// Open Android OS Init System

// Boot stages
typedef enum {
    OAOS_BOOT_STAGE_EARLY = 0,      // Kernel and basic hardware
    OAOS_BOOT_STAGE_MOUNT = 1,      // Mount filesystems
    OAOS_BOOT_STAGE_SERVICES = 2,   // Start system services
    OAOS_BOOT_STAGE_FRAMEWORK = 3,  // Start application framework
    OAOS_BOOT_STAGE_APPS = 4,       // Start system applications
    OAOS_BOOT_STAGE_READY = 5       // System ready
} oaos_boot_stage_t;

// Service states
typedef enum {
    OAOS_SERVICE_STATE_STOPPED = 0,
    OAOS_SERVICE_STATE_STARTING = 1,
    OAOS_SERVICE_STATE_RUNNING = 2,
    OAOS_SERVICE_STATE_STOPPING = 3,
    OAOS_SERVICE_STATE_FAILED = 4
} oaos_service_state_t;

// Service definition
typedef struct {
    const char* name;
    const char* description;
    const char* executable;
    const char** arguments;
    const char** environment;
    const char** dependencies;     // Services this depends on
    bool critical;                 // System critical service
    bool oneshot;                  // Run once and exit
    unsigned int restart_delay;    // Seconds to wait before restart
    unsigned int max_restarts;     // Maximum restart attempts
} oaos_service_definition_t;

// Service handle
typedef struct oaos_service* oaos_service_handle_t;

// Init system functions
oaos_result_t oaos_init_system(void);
oaos_result_t oaos_init_cleanup(void);

// Service management
oaos_result_t oaos_init_register_service(const oaos_service_definition_t* service);
oaos_result_t oaos_init_start_service(const char* name);
oaos_result_t oaos_init_stop_service(const char* name);
oaos_result_t oaos_init_restart_service(const char* name);
oaos_service_state_t oaos_init_get_service_state(const char* name);

// Boot stage management
oaos_result_t oaos_init_advance_boot_stage(oaos_boot_stage_t stage);
oaos_boot_stage_t oaos_init_get_boot_stage(void);
bool oaos_init_is_boot_complete(void);

// Recovery and safe mode
oaos_result_t oaos_init_enter_safe_mode(void);
oaos_result_t oaos_init_enter_recovery_mode(void);
bool oaos_init_is_safe_mode(void);
bool oaos_init_is_recovery_mode(void);

// System shutdown
oaos_result_t oaos_init_shutdown(bool reboot);

#ifdef __cplusplus
}
#endif