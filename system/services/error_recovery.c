/*
 * Open Android OS Error Handling and Recovery System
 * 
 * Provides comprehensive error reporting, tracking, and automatic
 * recovery mechanisms for all system components.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>

#include "oaos/system_integration.h"

#define MAX_ERROR_REPORTS 10000
#define MAX_RECOVERY_ATTEMPTS 3
#define RECOVERY_COOLDOWN_SECONDS 60
#define ERROR_THRESHOLD_PER_HOUR 10

// Recovery strategy types
typedef enum {
    RECOVERY_STRATEGY_RESTART_SERVICE = 0,
    RECOVERY_STRATEGY_RESTART_DEPENDENCIES,
    RECOVERY_STRATEGY_SYSTEM_RESTART,
    RECOVERY_STRATEGY_SAFE_MODE,
    RECOVERY_STRATEGY_MANUAL_INTERVENTION
} recovery_strategy_t;

// Recovery action
typedef struct recovery_action {
    oaos_service_id_t target_service;
    recovery_strategy_t strategy;
    time_t scheduled_time;
    int attempt_count;
    bool completed;
    bool successful;
    char description[256];
    struct recovery_action* next;
} recovery_action_t;

// Service error statistics
typedef struct service_error_stats {
    oaos_service_id_t service_id;
    uint32_t total_errors;
    uint32_t errors_last_hour;
    uint32_t errors_last_day;
    time_t last_error_time;
    time_t last_recovery_time;
    uint32_t recovery_attempts;
    bool in_recovery;
    recovery_strategy_t last_recovery_strategy;
} service_error_stats_t;

// Global error handling state
static oaos_error_report_t g_error_reports[MAX_ERROR_REPORTS];
static size_t g_error_count = 0;
static size_t g_error_index = 0;
static pthread_mutex_t g_error_mutex = PTHREAD_MUTEX_INITIALIZER;

static service_error_stats_t g_service_stats[OAOS_SERVICE_COUNT];
static pthread_mutex_t g_stats_mutex = PTHREAD_MUTEX_INITIALIZER;

static recovery_action_t* g_recovery_queue = NULL;
static pthread_mutex_t g_recovery_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_recovery_cond = PTHREAD_COND_INITIALIZER;

static pthread_t g_recovery_thread;
static volatile bool g_error_system_running = false;

// Function declarations
static void* recovery_thread_func(void* arg);
static recovery_strategy_t determine_recovery_strategy(oaos_service_id_t service);
static int execute_recovery_action(recovery_action_t* action);
static int restart_service_recovery(oaos_service_id_t service);
static int restart_dependencies_recovery(oaos_service_id_t service);
static int system_restart_recovery(void);
static int safe_mode_recovery(void);
static void update_service_error_stats(oaos_service_id_t service);
static void schedule_recovery_action(oaos_service_id_t service, recovery_strategy_t strategy);
static bool is_service_critical(oaos_service_id_t service);
static void cleanup_old_error_reports(void);
static const char* recovery_strategy_to_string(recovery_strategy_t strategy);

int oaos_error_init(void) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "ERROR_RECOVERY", "Initializing error handling system");
    
    // Initialize error reports
    memset(g_error_reports, 0, sizeof(g_error_reports));
    
    // Initialize service statistics
    for (int i = 0; i < OAOS_SERVICE_COUNT; i++) {
        memset(&g_service_stats[i], 0, sizeof(service_error_stats_t));
        g_service_stats[i].service_id = i;
    }
    
    g_error_system_running = true;
    
    // Start recovery thread
    if (pthread_create(&g_recovery_thread, NULL, recovery_thread_func, NULL) != 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "ERROR_RECOVERY", 
                 "Failed to create recovery thread");
        return -1;
    }
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "ERROR_RECOVERY", 
             "Error handling system initialized successfully");
    return 0;
}

void oaos_error_cleanup(void) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "ERROR_RECOVERY", "Cleaning up error handling system");
    
    g_error_system_running = false;
    
    // Wake up recovery thread
    pthread_cond_broadcast(&g_recovery_cond);
    
    // Wait for recovery thread to finish
    pthread_join(g_recovery_thread, NULL);
    
    // Cleanup recovery queue
    pthread_mutex_lock(&g_recovery_mutex);
    recovery_action_t* action = g_recovery_queue;
    while (action) {
        recovery_action_t* next = action->next;
        free(action);
        action = next;
    }
    g_recovery_queue = NULL;
    pthread_mutex_unlock(&g_recovery_mutex);
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "ERROR_RECOVERY", 
             "Error handling system cleanup completed");
}

int oaos_error_report(oaos_service_id_t service, int error_code, 
                     const char* error_message, const char* stack_trace) {
    if (service >= OAOS_SERVICE_COUNT) {
        return -1;
    }
    
    pthread_mutex_lock(&g_error_mutex);
    
    // Create error report
    oaos_error_report_t* report = &g_error_reports[g_error_index];
    
    report->service = service;
    report->timestamp = time(NULL);
    report->error_code = error_code;
    report->recovery_attempted = false;
    report->recovery_successful = false;
    
    strncpy(report->error_message, error_message ? error_message : "Unknown error", 
            sizeof(report->error_message) - 1);
    strncpy(report->stack_trace, stack_trace ? stack_trace : "No stack trace", 
            sizeof(report->stack_trace) - 1);
    
    // Update circular buffer
    g_error_index = (g_error_index + 1) % MAX_ERROR_REPORTS;
    if (g_error_count < MAX_ERROR_REPORTS) {
        g_error_count++;
    }
    
    pthread_mutex_unlock(&g_error_mutex);
    
    // Update service statistics
    update_service_error_stats(service);
    
    // Log the error
    oaos_log(OAOS_LOG_LEVEL_ERROR, "ERROR_RECOVERY", 
             "Error reported by service %s: [%d] %s", 
             oaos_service_id_to_string(service), error_code, error_message);
    
    // Publish error event
    oaos_event_publish(OAOS_EVENT_SERVICE_ERROR, &service, sizeof(service));
    
    // Determine if recovery is needed
    recovery_strategy_t strategy = determine_recovery_strategy(service);
    if (strategy != RECOVERY_STRATEGY_MANUAL_INTERVENTION) {
        schedule_recovery_action(service, strategy);
    }
    
    // Cleanup old reports periodically
    if (g_error_count % 100 == 0) {
        cleanup_old_error_reports();
    }
    
    return 0;
}

int oaos_error_attempt_recovery(oaos_service_id_t service) {
    if (service >= OAOS_SERVICE_COUNT) {
        return -1;
    }
    
    recovery_strategy_t strategy = determine_recovery_strategy(service);
    schedule_recovery_action(service, strategy);
    
    return 0;
}

oaos_error_report_t* oaos_error_get_recent_reports(size_t* count) {
    pthread_mutex_lock(&g_error_mutex);
    
    size_t report_count = (g_error_count < 100) ? g_error_count : 100;
    if (report_count == 0) {
        *count = 0;
        pthread_mutex_unlock(&g_error_mutex);
        return NULL;
    }
    
    oaos_error_report_t* reports = malloc(report_count * sizeof(oaos_error_report_t));
    if (!reports) {
        *count = 0;
        pthread_mutex_unlock(&g_error_mutex);
        return NULL;
    }
    
    // Copy most recent reports
    size_t start_index = (g_error_index + MAX_ERROR_REPORTS - report_count) % MAX_ERROR_REPORTS;
    
    for (size_t i = 0; i < report_count; i++) {
        size_t index = (start_index + i) % MAX_ERROR_REPORTS;
        reports[i] = g_error_reports[index];
    }
    
    *count = report_count;
    pthread_mutex_unlock(&g_error_mutex);
    
    return reports;
}

static void* recovery_thread_func(void* arg) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "ERROR_RECOVERY", "Recovery thread started");
    
    while (g_error_system_running) {
        pthread_mutex_lock(&g_recovery_mutex);
        
        // Wait for recovery actions or timeout
        struct timespec timeout;
        clock_gettime(CLOCK_REALTIME, &timeout);
        timeout.tv_sec += 5; // 5 second timeout
        
        while (g_recovery_queue == NULL && g_error_system_running) {
            pthread_cond_timedwait(&g_recovery_cond, &g_recovery_mutex, &timeout);
        }
        
        if (!g_error_system_running) {
            pthread_mutex_unlock(&g_recovery_mutex);
            break;
        }
        
        // Process recovery actions
        recovery_action_t* action = g_recovery_queue;
        if (action) {
            g_recovery_queue = action->next;
        }
        
        pthread_mutex_unlock(&g_recovery_mutex);
        
        if (action) {
            time_t now = time(NULL);
            
            // Check if it's time to execute the action
            if (now >= action->scheduled_time) {
                oaos_log(OAOS_LOG_LEVEL_INFO, "ERROR_RECOVERY", 
                         "Executing recovery action for service %s: %s", 
                         oaos_service_id_to_string(action->target_service),
                         recovery_strategy_to_string(action->strategy));
                
                int result = execute_recovery_action(action);
                
                action->completed = true;
                action->successful = (result == 0);
                
                // Update error report
                pthread_mutex_lock(&g_error_mutex);
                for (size_t i = 0; i < g_error_count; i++) {
                    size_t index = (g_error_index + MAX_ERROR_REPORTS - g_error_count + i) % MAX_ERROR_REPORTS;
                    if (g_error_reports[index].service == action->target_service &&
                        !g_error_reports[index].recovery_attempted) {
                        g_error_reports[index].recovery_attempted = true;
                        g_error_reports[index].recovery_successful = action->successful;
                        break;
                    }
                }
                pthread_mutex_unlock(&g_error_mutex);
                
                if (action->successful) {
                    oaos_log(OAOS_LOG_LEVEL_INFO, "ERROR_RECOVERY", 
                             "Recovery successful for service %s", 
                             oaos_service_id_to_string(action->target_service));
                } else {
                    oaos_log(OAOS_LOG_LEVEL_ERROR, "ERROR_RECOVERY", 
                             "Recovery failed for service %s", 
                             oaos_service_id_to_string(action->target_service));
                    
                    // If recovery failed and it's a critical service, escalate
                    if (is_service_critical(action->target_service)) {
                        if (action->strategy < RECOVERY_STRATEGY_SYSTEM_RESTART) {
                            schedule_recovery_action(action->target_service, 
                                                   action->strategy + 1);
                        }
                    }
                }
            } else {
                // Not time yet, put back in queue
                pthread_mutex_lock(&g_recovery_mutex);
                action->next = g_recovery_queue;
                g_recovery_queue = action;
                pthread_mutex_unlock(&g_recovery_mutex);
                action = NULL; // Don't free it
            }
            
            if (action) {
                free(action);
            }
        }
    }
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "ERROR_RECOVERY", "Recovery thread stopped");
    return NULL;
}

static recovery_strategy_t determine_recovery_strategy(oaos_service_id_t service) {
    pthread_mutex_lock(&g_stats_mutex);
    
    service_error_stats_t* stats = &g_service_stats[service];
    recovery_strategy_t strategy = RECOVERY_STRATEGY_RESTART_SERVICE;
    
    // Determine strategy based on error frequency and service criticality
    if (stats->errors_last_hour > ERROR_THRESHOLD_PER_HOUR) {
        if (is_service_critical(service)) {
            strategy = RECOVERY_STRATEGY_SYSTEM_RESTART;
        } else {
            strategy = RECOVERY_STRATEGY_RESTART_DEPENDENCIES;
        }
    } else if (stats->recovery_attempts > MAX_RECOVERY_ATTEMPTS) {
        if (is_service_critical(service)) {
            strategy = RECOVERY_STRATEGY_SAFE_MODE;
        } else {
            strategy = RECOVERY_STRATEGY_MANUAL_INTERVENTION;
        }
    } else {
        // Standard restart strategy
        strategy = RECOVERY_STRATEGY_RESTART_SERVICE;
    }
    
    pthread_mutex_unlock(&g_stats_mutex);
    
    return strategy;
}

static int execute_recovery_action(recovery_action_t* action) {
    switch (action->strategy) {
        case RECOVERY_STRATEGY_RESTART_SERVICE:
            return restart_service_recovery(action->target_service);
            
        case RECOVERY_STRATEGY_RESTART_DEPENDENCIES:
            return restart_dependencies_recovery(action->target_service);
            
        case RECOVERY_STRATEGY_SYSTEM_RESTART:
            return system_restart_recovery();
            
        case RECOVERY_STRATEGY_SAFE_MODE:
            return safe_mode_recovery();
            
        case RECOVERY_STRATEGY_MANUAL_INTERVENTION:
        default:
            oaos_log(OAOS_LOG_LEVEL_WARN, "ERROR_RECOVERY", 
                     "Manual intervention required for service %s", 
                     oaos_service_id_to_string(action->target_service));
            return -1;
    }
}

static int restart_service_recovery(oaos_service_id_t service) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "ERROR_RECOVERY", 
             "Attempting to restart service: %s", oaos_service_id_to_string(service));
    
    // Use system integration manager to restart the service
    int result = oaos_system_restart_service(service);
    
    if (result == 0) {
        pthread_mutex_lock(&g_stats_mutex);
        g_service_stats[service].last_recovery_time = time(NULL);
        g_service_stats[service].recovery_attempts++;
        g_service_stats[service].in_recovery = false;
        pthread_mutex_unlock(&g_stats_mutex);
    }
    
    return result;
}

static int restart_dependencies_recovery(oaos_service_id_t service) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "ERROR_RECOVERY", 
             "Attempting to restart service and dependencies: %s", 
             oaos_service_id_to_string(service));
    
    // Get service descriptor to find dependencies
    oaos_service_descriptor_t* descriptor = oaos_service_get_descriptor(service);
    if (!descriptor) {
        return -1;
    }
    
    // Restart dependencies first
    for (size_t i = 0; i < descriptor->dependency_count; i++) {
        oaos_service_id_t dep_id = oaos_service_string_to_id(descriptor->dependencies[i]);
        if (dep_id != OAOS_SERVICE_COUNT) {
            oaos_system_restart_service(dep_id);
            sleep(2); // Wait between restarts
        }
    }
    
    // Then restart the service itself
    return restart_service_recovery(service);
}

static int system_restart_recovery(void) {
    oaos_log(OAOS_LOG_LEVEL_WARN, "ERROR_RECOVERY", 
             "Initiating system restart for recovery");
    
    // Publish system shutdown event
    oaos_event_publish(OAOS_EVENT_SYSTEM_SHUTDOWN, NULL, 0);
    
    // Give services time to shutdown gracefully
    sleep(10);
    
    // Initiate system restart
    system("reboot");
    
    return 0;
}

static int safe_mode_recovery(void) {
    oaos_log(OAOS_LOG_LEVEL_WARN, "ERROR_RECOVERY", 
             "Initiating safe mode recovery");
    
    // Create safe mode flag file
    FILE* safe_mode_file = fopen("/var/lib/oaos/safe_mode", "w");
    if (safe_mode_file) {
        fprintf(safe_mode_file, "safe_mode_enabled=1\n");
        fprintf(safe_mode_file, "timestamp=%ld\n", time(NULL));
        fclose(safe_mode_file);
    }
    
    // Stop non-critical services
    for (int i = 0; i < OAOS_SERVICE_COUNT; i++) {
        if (!is_service_critical(i)) {
            oaos_service_descriptor_t* descriptor = oaos_service_get_descriptor(i);
            if (descriptor && descriptor->state == OAOS_SERVICE_STATE_RUNNING) {
                oaos_log(OAOS_LOG_LEVEL_INFO, "ERROR_RECOVERY", 
                         "Stopping non-critical service for safe mode: %s", 
                         descriptor->name);
                // Stop service (implementation would call actual stop function)
            }
        }
    }
    
    return 0;
}

static void update_service_error_stats(oaos_service_id_t service) {
    pthread_mutex_lock(&g_stats_mutex);
    
    service_error_stats_t* stats = &g_service_stats[service];
    time_t now = time(NULL);
    
    stats->total_errors++;
    stats->last_error_time = now;
    
    // Update hourly count
    if (now - stats->last_error_time < 3600) {
        stats->errors_last_hour++;
    } else {
        stats->errors_last_hour = 1;
    }
    
    // Update daily count
    if (now - stats->last_error_time < 86400) {
        stats->errors_last_day++;
    } else {
        stats->errors_last_day = 1;
    }
    
    pthread_mutex_unlock(&g_stats_mutex);
}

static void schedule_recovery_action(oaos_service_id_t service, recovery_strategy_t strategy) {
    pthread_mutex_lock(&g_recovery_mutex);
    
    // Check if there's already a pending recovery action for this service
    recovery_action_t* existing = g_recovery_queue;
    while (existing) {
        if (existing->target_service == service && !existing->completed) {
            pthread_mutex_unlock(&g_recovery_mutex);
            return; // Already scheduled
        }
        existing = existing->next;
    }
    
    // Create new recovery action
    recovery_action_t* action = malloc(sizeof(recovery_action_t));
    if (!action) {
        pthread_mutex_unlock(&g_recovery_mutex);
        return;
    }
    
    action->target_service = service;
    action->strategy = strategy;
    action->scheduled_time = time(NULL) + RECOVERY_COOLDOWN_SECONDS;
    action->attempt_count = 0;
    action->completed = false;
    action->successful = false;
    action->next = NULL;
    
    snprintf(action->description, sizeof(action->description), 
             "Recovery action for service %s using strategy %s", 
             oaos_service_id_to_string(service), 
             recovery_strategy_to_string(strategy));
    
    // Add to queue
    action->next = g_recovery_queue;
    g_recovery_queue = action;
    
    pthread_cond_signal(&g_recovery_cond);
    pthread_mutex_unlock(&g_recovery_mutex);
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "ERROR_RECOVERY", 
             "Scheduled recovery action for service %s: %s", 
             oaos_service_id_to_string(service), 
             recovery_strategy_to_string(strategy));
}

static bool is_service_critical(oaos_service_id_t service) {
    // Critical services that are essential for system operation
    switch (service) {
        case OAOS_SERVICE_INIT:
        case OAOS_SERVICE_HAL:
        case OAOS_SERVICE_SECURITY_MANAGER:
        case OAOS_SERVICE_PRIVACY_MANAGER:
            return true;
        default:
            return false;
    }
}

static void cleanup_old_error_reports(void) {
    // This function could implement cleanup of very old error reports
    // to prevent memory usage from growing indefinitely
    oaos_log(OAOS_LOG_LEVEL_DEBUG, "ERROR_RECOVERY", 
             "Cleaning up old error reports (placeholder)");
}

static const char* recovery_strategy_to_string(recovery_strategy_t strategy) {
    switch (strategy) {
        case RECOVERY_STRATEGY_RESTART_SERVICE: return "RESTART_SERVICE";
        case RECOVERY_STRATEGY_RESTART_DEPENDENCIES: return "RESTART_DEPENDENCIES";
        case RECOVERY_STRATEGY_SYSTEM_RESTART: return "SYSTEM_RESTART";
        case RECOVERY_STRATEGY_SAFE_MODE: return "SAFE_MODE";
        case RECOVERY_STRATEGY_MANUAL_INTERVENTION: return "MANUAL_INTERVENTION";
        default: return "UNKNOWN";
    }
}