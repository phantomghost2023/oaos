#include "oaos/init.h"
#include "oaos/common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/mount.h>
#include <pthread.h>
#include <signal.h>
#include <errno.h>

#define MAX_SERVICES 64
#define MAX_SERVICE_NAME_LEN 64

// Service runtime information
struct oaos_service {
    oaos_service_definition_t definition;
    oaos_service_state_t state;
    pid_t pid;
    unsigned int restart_count;
    time_t last_start_time;
    time_t last_failure_time;
};

// Global init state
static struct {
    bool initialized;
    oaos_boot_stage_t current_stage;
    bool safe_mode;
    bool recovery_mode;
    pthread_mutex_t mutex;
    struct oaos_service services[MAX_SERVICES];
    size_t service_count;
} g_init_state = { .initialized = false };

// Signal handler for child processes
static void sigchld_handler(int sig)
{
    pid_t pid;
    int status;
    
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        // Find the service that exited
        pthread_mutex_lock(&g_init_state.mutex);
        
        for (size_t i = 0; i < g_init_state.service_count; i++) {
            struct oaos_service* service = &g_init_state.services[i];
            if (service->pid == pid) {
                service->pid = 0;
                
                if (WIFEXITED(status)) {
                    int exit_code = WEXITSTATUS(status);
                    if (exit_code == 0 && service->definition.oneshot) {
                        service->state = OAOS_SERVICE_STATE_STOPPED;
                        oaos_log(OAOS_LOG_INFO, "INIT", "Service %s completed successfully", 
                                service->definition.name);
                    } else if (exit_code != 0) {
                        service->state = OAOS_SERVICE_STATE_FAILED;
                        service->last_failure_time = time(NULL);
                        oaos_log(OAOS_LOG_ERROR, "INIT", "Service %s failed with exit code %d", 
                                service->definition.name, exit_code);
                        
                        // Restart if not critical or if restart attempts remain
                        if (!service->definition.critical && 
                            service->restart_count < service->definition.max_restarts) {
                            oaos_log(OAOS_LOG_INFO, "INIT", "Scheduling restart for service %s", 
                                    service->definition.name);
                            // TODO: Schedule restart after delay
                        }
                    }
                } else if (WIFSIGNALED(status)) {
                    int signal = WTERMSIG(status);
                    service->state = OAOS_SERVICE_STATE_FAILED;
                    service->last_failure_time = time(NULL);
                    oaos_log(OAOS_LOG_ERROR, "INIT", "Service %s killed by signal %d", 
                            service->definition.name, signal);
                }
                break;
            }
        }
        
        pthread_mutex_unlock(&g_init_state.mutex);
    }
}

oaos_result_t oaos_init_system(void)
{
    if (g_init_state.initialized) {
        return OAOS_SUCCESS;
    }
    
    // Initialize mutex
    if (pthread_mutex_init(&g_init_state.mutex, NULL) != 0) {
        oaos_log(OAOS_LOG_ERROR, "INIT", "Failed to initialize mutex");
        return OAOS_ERROR_NO_MEMORY;
    }
    
    // Set up signal handler for child processes
    struct sigaction sa;
    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    if (sigaction(SIGCHLD, &sa, NULL) == -1) {
        oaos_log(OAOS_LOG_ERROR, "INIT", "Failed to set up SIGCHLD handler");
        pthread_mutex_destroy(&g_init_state.mutex);
        return OAOS_ERROR_IO;
    }
    
    // Initialize state
    g_init_state.current_stage = OAOS_BOOT_STAGE_EARLY;
    g_init_state.safe_mode = false;
    g_init_state.recovery_mode = false;
    g_init_state.service_count = 0;
    memset(g_init_state.services, 0, sizeof(g_init_state.services));
    
    g_init_state.initialized = true;
    
    oaos_log(OAOS_LOG_INFO, "INIT", "Open Android OS init system started");
    return OAOS_SUCCESS;
}

oaos_result_t oaos_init_cleanup(void)
{
    if (!g_init_state.initialized) {
        return OAOS_SUCCESS;
    }
    
    pthread_mutex_lock(&g_init_state.mutex);
    
    // Stop all running services
    for (size_t i = 0; i < g_init_state.service_count; i++) {
        struct oaos_service* service = &g_init_state.services[i];
        if (service->state == OAOS_SERVICE_STATE_RUNNING && service->pid > 0) {
            oaos_log(OAOS_LOG_INFO, "INIT", "Stopping service %s", service->definition.name);
            kill(service->pid, SIGTERM);
            
            // Wait a bit for graceful shutdown
            sleep(2);
            
            // Force kill if still running
            if (kill(service->pid, 0) == 0) {
                kill(service->pid, SIGKILL);
            }
        }
    }
    
    g_init_state.service_count = 0;
    g_init_state.initialized = false;
    
    pthread_mutex_unlock(&g_init_state.mutex);
    pthread_mutex_destroy(&g_init_state.mutex);
    
    oaos_log(OAOS_LOG_INFO, "INIT", "Init system cleaned up");
    return OAOS_SUCCESS;
}

oaos_result_t oaos_init_register_service(const oaos_service_definition_t* service)
{
    if (!g_init_state.initialized || !service || !service->name) {
        return OAOS_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_init_state.mutex);
    
    // Check if service already registered
    for (size_t i = 0; i < g_init_state.service_count; i++) {
        if (strcmp(g_init_state.services[i].definition.name, service->name) == 0) {
            pthread_mutex_unlock(&g_init_state.mutex);
            return OAOS_ERROR_INVALID_PARAM;
        }
    }
    
    // Check capacity
    if (g_init_state.service_count >= MAX_SERVICES) {
        pthread_mutex_unlock(&g_init_state.mutex);
        return OAOS_ERROR_NO_MEMORY;
    }
    
    // Register service
    struct oaos_service* new_service = &g_init_state.services[g_init_state.service_count];
    memcpy(&new_service->definition, service, sizeof(oaos_service_definition_t));
    new_service->state = OAOS_SERVICE_STATE_STOPPED;
    new_service->pid = 0;
    new_service->restart_count = 0;
    new_service->last_start_time = 0;
    new_service->last_failure_time = 0;
    
    g_init_state.service_count++;
    
    pthread_mutex_unlock(&g_init_state.mutex);
    
    oaos_log(OAOS_LOG_INFO, "INIT", "Registered service: %s", service->name);
    return OAOS_SUCCESS;
}

static struct oaos_service* find_service(const char* name)
{
    for (size_t i = 0; i < g_init_state.service_count; i++) {
        if (strcmp(g_init_state.services[i].definition.name, name) == 0) {
            return &g_init_state.services[i];
        }
    }
    return NULL;
}

oaos_result_t oaos_init_start_service(const char* name)
{
    if (!g_init_state.initialized || !name) {
        return OAOS_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_init_state.mutex);
    
    struct oaos_service* service = find_service(name);
    if (!service) {
        pthread_mutex_unlock(&g_init_state.mutex);
        return OAOS_ERROR_NOT_FOUND;
    }
    
    if (service->state == OAOS_SERVICE_STATE_RUNNING) {
        pthread_mutex_unlock(&g_init_state.mutex);
        return OAOS_SUCCESS; // Already running
    }
    
    // Start dependencies first
    if (service->definition.dependencies) {
        for (int i = 0; service->definition.dependencies[i]; i++) {
            const char* dep_name = service->definition.dependencies[i];
            struct oaos_service* dep_service = find_service(dep_name);
            if (!dep_service || dep_service->state != OAOS_SERVICE_STATE_RUNNING) {
                oaos_log(OAOS_LOG_INFO, "INIT", "Starting dependency %s for service %s", 
                        dep_name, name);
                pthread_mutex_unlock(&g_init_state.mutex);
                oaos_result_t result = oaos_init_start_service(dep_name);
                if (result != OAOS_SUCCESS) {
                    return result;
                }
                pthread_mutex_lock(&g_init_state.mutex);
            }
        }
    }
    
    service->state = OAOS_SERVICE_STATE_STARTING;
    service->last_start_time = time(NULL);
    
    // Fork and exec the service
    pid_t pid = fork();
    if (pid == 0) {
        // Child process
        if (service->definition.environment) {
            for (int i = 0; service->definition.environment[i]; i++) {
                putenv((char*)service->definition.environment[i]);
            }
        }
        
        // Execute the service
        if (service->definition.arguments) {
            execv(service->definition.executable, (char* const*)service->definition.arguments);
        } else {
            execl(service->definition.executable, service->definition.executable, NULL);
        }
        
        // If we get here, exec failed
        oaos_log(OAOS_LOG_ERROR, "INIT", "Failed to exec service %s: %s", 
                name, strerror(errno));
        exit(1);
    } else if (pid > 0) {
        // Parent process
        service->pid = pid;
        service->state = OAOS_SERVICE_STATE_RUNNING;
        oaos_log(OAOS_LOG_INFO, "INIT", "Started service %s (PID %d)", name, pid);
    } else {
        // Fork failed
        service->state = OAOS_SERVICE_STATE_FAILED;
        pthread_mutex_unlock(&g_init_state.mutex);
        oaos_log(OAOS_LOG_ERROR, "INIT", "Failed to fork service %s: %s", 
                name, strerror(errno));
        return OAOS_ERROR_IO;
    }
    
    pthread_mutex_unlock(&g_init_state.mutex);
    return OAOS_SUCCESS;
}

oaos_result_t oaos_init_stop_service(const char* name)
{
    if (!g_init_state.initialized || !name) {
        return OAOS_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_init_state.mutex);
    
    struct oaos_service* service = find_service(name);
    if (!service) {
        pthread_mutex_unlock(&g_init_state.mutex);
        return OAOS_ERROR_NOT_FOUND;
    }
    
    if (service->state != OAOS_SERVICE_STATE_RUNNING || service->pid <= 0) {
        pthread_mutex_unlock(&g_init_state.mutex);
        return OAOS_SUCCESS; // Already stopped
    }
    
    service->state = OAOS_SERVICE_STATE_STOPPING;
    
    // Send SIGTERM for graceful shutdown
    if (kill(service->pid, SIGTERM) == 0) {
        oaos_log(OAOS_LOG_INFO, "INIT", "Stopping service %s (PID %d)", name, service->pid);
    } else {
        oaos_log(OAOS_LOG_ERROR, "INIT", "Failed to stop service %s: %s", 
                name, strerror(errno));
        service->state = OAOS_SERVICE_STATE_FAILED;
        pthread_mutex_unlock(&g_init_state.mutex);
        return OAOS_ERROR_IO;
    }
    
    pthread_mutex_unlock(&g_init_state.mutex);
    return OAOS_SUCCESS;
}

oaos_service_state_t oaos_init_get_service_state(const char* name)
{
    if (!g_init_state.initialized || !name) {
        return OAOS_SERVICE_STATE_FAILED;
    }
    
    pthread_mutex_lock(&g_init_state.mutex);
    
    struct oaos_service* service = find_service(name);
    oaos_service_state_t state = service ? service->state : OAOS_SERVICE_STATE_FAILED;
    
    pthread_mutex_unlock(&g_init_state.mutex);
    return state;
}

oaos_result_t oaos_init_advance_boot_stage(oaos_boot_stage_t stage)
{
    if (!g_init_state.initialized) {
        return OAOS_ERROR_NOT_FOUND;
    }
    
    if (stage <= g_init_state.current_stage) {
        return OAOS_ERROR_INVALID_PARAM;
    }
    
    g_init_state.current_stage = stage;
    oaos_log(OAOS_LOG_INFO, "INIT", "Advanced to boot stage %d", stage);
    
    return OAOS_SUCCESS;
}

oaos_boot_stage_t oaos_init_get_boot_stage(void)
{
    return g_init_state.initialized ? g_init_state.current_stage : OAOS_BOOT_STAGE_EARLY;
}

bool oaos_init_is_boot_complete(void)
{
    return g_init_state.initialized && g_init_state.current_stage >= OAOS_BOOT_STAGE_READY;
}