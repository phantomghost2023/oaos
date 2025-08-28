/*
 * Open Android OS System Integration Framework
 * 
 * Provides centralized system integration, IPC, service orchestration,
 * error handling, and diagnostics for all system components.
 * 
 * Requirements: 5.4, 6.4
 */

#ifndef OAOS_SYSTEM_INTEGRATION_H
#define OAOS_SYSTEM_INTEGRATION_H

#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

// System service identifiers
typedef enum {
    OAOS_SERVICE_INIT = 0,
    OAOS_SERVICE_HAL,
    OAOS_SERVICE_PRIVACY_MANAGER,
    OAOS_SERVICE_SECURITY_MANAGER,
    OAOS_SERVICE_UPDATE_MANAGER,
    OAOS_SERVICE_PACKAGE_MANAGER,
    OAOS_SERVICE_LAUNCHER,
    OAOS_SERVICE_SETTINGS,
    OAOS_SERVICE_FILE_MANAGER,
    OAOS_SERVICE_UI_FRAMEWORK,
    OAOS_SERVICE_NATIVE_API,
    OAOS_SERVICE_MICROG,
    OAOS_SERVICE_COMPATIBILITY,
    OAOS_SERVICE_BACKUP,
    OAOS_SERVICE_MIGRATION_TOOLS,
    OAOS_SERVICE_PERFORMANCE,
    OAOS_SERVICE_COUNT
} oaos_service_id_t;

// Service states
typedef enum {
    OAOS_SERVICE_STATE_STOPPED = 0,
    OAOS_SERVICE_STATE_STARTING,
    OAOS_SERVICE_STATE_RUNNING,
    OAOS_SERVICE_STATE_STOPPING,
    OAOS_SERVICE_STATE_ERROR,
    OAOS_SERVICE_STATE_RECOVERY
} oaos_service_state_t;

// Service priorities for startup ordering
typedef enum {
    OAOS_SERVICE_PRIORITY_CRITICAL = 0,  // HAL, Init
    OAOS_SERVICE_PRIORITY_HIGH = 1,      // Security, Privacy
    OAOS_SERVICE_PRIORITY_NORMAL = 2,    // Most services
    OAOS_SERVICE_PRIORITY_LOW = 3        // UI applications
} oaos_service_priority_t;

// IPC message types
typedef enum {
    OAOS_IPC_MSG_SERVICE_REGISTER = 1,
    OAOS_IPC_MSG_SERVICE_UNREGISTER,
    OAOS_IPC_MSG_SERVICE_QUERY,
    OAOS_IPC_MSG_SERVICE_CALL,
    OAOS_IPC_MSG_SERVICE_RESPONSE,
    OAOS_IPC_MSG_EVENT_PUBLISH,
    OAOS_IPC_MSG_EVENT_SUBSCRIBE,
    OAOS_IPC_MSG_HEALTH_CHECK,
    OAOS_IPC_MSG_SHUTDOWN_REQUEST,
    OAOS_IPC_MSG_ERROR_REPORT
} oaos_ipc_msg_type_t;

// System events
typedef enum {
    OAOS_EVENT_SYSTEM_STARTUP = 1,
    OAOS_EVENT_SYSTEM_SHUTDOWN,
    OAOS_EVENT_SERVICE_STARTED,
    OAOS_EVENT_SERVICE_STOPPED,
    OAOS_EVENT_SERVICE_ERROR,
    OAOS_EVENT_PERMISSION_REQUESTED,
    OAOS_EVENT_SECURITY_ALERT,
    OAOS_EVENT_UPDATE_AVAILABLE,
    OAOS_EVENT_LOW_MEMORY,
    OAOS_EVENT_LOW_BATTERY,
    OAOS_EVENT_NETWORK_CHANGED,
    OAOS_EVENT_USER_LOGIN,
    OAOS_EVENT_USER_LOGOUT
} oaos_system_event_t;

// Log levels
typedef enum {
    OAOS_LOG_LEVEL_TRACE = 0,
    OAOS_LOG_LEVEL_DEBUG,
    OAOS_LOG_LEVEL_INFO,
    OAOS_LOG_LEVEL_WARN,
    OAOS_LOG_LEVEL_ERROR,
    OAOS_LOG_LEVEL_FATAL
} oaos_log_level_t;

// Service descriptor
typedef struct {
    oaos_service_id_t id;
    char name[64];
    char socket_path[256];
    oaos_service_priority_t priority;
    oaos_service_state_t state;
    pid_t pid;
    time_t start_time;
    time_t last_heartbeat;
    uint32_t restart_count;
    bool auto_restart;
    char dependencies[16][64];  // Service names this depends on
    size_t dependency_count;
} oaos_service_descriptor_t;

// IPC message structure
typedef struct {
    oaos_ipc_msg_type_t type;
    oaos_service_id_t source;
    oaos_service_id_t destination;
    uint32_t sequence_id;
    size_t payload_size;
    char payload[];
} oaos_ipc_message_t;

// System event structure
typedef struct {
    oaos_system_event_t type;
    oaos_service_id_t source;
    time_t timestamp;
    size_t data_size;
    char data[];
} oaos_system_event_data_t;

// Error report structure
typedef struct {
    oaos_service_id_t service;
    time_t timestamp;
    int error_code;
    char error_message[256];
    char stack_trace[1024];
    bool recovery_attempted;
    bool recovery_successful;
} oaos_error_report_t;

// System health status
typedef struct {
    bool system_healthy;
    uint32_t total_services;
    uint32_t running_services;
    uint32_t error_services;
    uint64_t total_memory_kb;
    uint64_t available_memory_kb;
    uint32_t cpu_usage_percent;
    uint32_t battery_level_percent;
    time_t uptime_seconds;
    uint32_t total_errors_24h;
} oaos_system_health_t;

// Function declarations

// System Integration Manager
int oaos_system_integration_init(void);
void oaos_system_integration_cleanup(void);
int oaos_system_start_services(void);
int oaos_system_stop_services(void);
int oaos_system_restart_service(oaos_service_id_t service_id);
oaos_system_health_t oaos_system_get_health(void);

// Service Management
int oaos_service_register(const oaos_service_descriptor_t* descriptor);
int oaos_service_unregister(oaos_service_id_t service_id);
oaos_service_descriptor_t* oaos_service_get_descriptor(oaos_service_id_t service_id);
oaos_service_state_t oaos_service_get_state(oaos_service_id_t service_id);
int oaos_service_set_state(oaos_service_id_t service_id, oaos_service_state_t state);
int oaos_service_send_heartbeat(oaos_service_id_t service_id);

// IPC Framework
int oaos_ipc_init(void);
void oaos_ipc_cleanup(void);
int oaos_ipc_send_message(const oaos_ipc_message_t* message);
int oaos_ipc_receive_message(oaos_ipc_message_t** message, int timeout_ms);
int oaos_ipc_call_service(oaos_service_id_t service, const void* request, 
                         size_t request_size, void** response, size_t* response_size);

// Event System
int oaos_event_init(void);
void oaos_event_cleanup(void);
int oaos_event_publish(oaos_system_event_t event, const void* data, size_t data_size);
int oaos_event_subscribe(oaos_system_event_t event, 
                        void (*callback)(const oaos_system_event_data_t*));
int oaos_event_unsubscribe(oaos_system_event_t event, 
                          void (*callback)(const oaos_system_event_data_t*));

// Error Handling and Recovery
int oaos_error_init(void);
void oaos_error_cleanup(void);
int oaos_error_report(oaos_service_id_t service, int error_code, 
                     const char* error_message, const char* stack_trace);
int oaos_error_attempt_recovery(oaos_service_id_t service);
oaos_error_report_t* oaos_error_get_recent_reports(size_t* count);

// Logging and Diagnostics
int oaos_log_init(void);
void oaos_log_cleanup(void);
void oaos_log(oaos_log_level_t level, const char* component, const char* format, ...);
void oaos_log_with_context(oaos_log_level_t level, const char* component, 
                          oaos_service_id_t service, const char* format, ...);
int oaos_log_set_level(oaos_log_level_t level);
int oaos_log_rotate(void);
char** oaos_log_get_recent_entries(size_t count, size_t* actual_count);

// Diagnostics
typedef struct {
    char component[64];
    char test_name[128];
    bool passed;
    char details[256];
    time_t timestamp;
} oaos_diagnostic_result_t;

int oaos_diagnostics_run_all(oaos_diagnostic_result_t** results, size_t* count);
int oaos_diagnostics_run_service(oaos_service_id_t service, 
                                oaos_diagnostic_result_t** results, size_t* count);
int oaos_diagnostics_run_connectivity_test(void);
int oaos_diagnostics_run_performance_test(void);
int oaos_diagnostics_run_security_test(void);

// Utility functions
const char* oaos_service_id_to_string(oaos_service_id_t id);
oaos_service_id_t oaos_service_string_to_id(const char* name);
const char* oaos_service_state_to_string(oaos_service_state_t state);
const char* oaos_log_level_to_string(oaos_log_level_t level);

#ifdef __cplusplus
}
#endif

#endif // OAOS_SYSTEM_INTEGRATION_H