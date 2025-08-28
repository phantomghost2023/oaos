/*
 * Open Android OS System Integration Manager
 * 
 * Central orchestration service that manages all system services,
 * provides IPC framework, handles startup/shutdown, error recovery,
 * and comprehensive logging/diagnostics.
 * 
 * Requirements: 5.4, 6.4
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <stdarg.h>
#include <fcntl.h>
#include <syslog.h>

#include "oaos/system_integration.h"

#define SYSTEM_INTEGRATION_SOCKET "/var/run/oaos/system_integration.sock"
#define MAX_CLIENTS 64
#define MAX_LOG_ENTRIES 10000
#define LOG_FILE_PATH "/var/log/oaos/system.log"
#define HEARTBEAT_TIMEOUT_SECONDS 30
#define MAX_RESTART_ATTEMPTS 3

// Global state
static volatile bool g_running = true;
static pthread_mutex_t g_system_mutex = PTHREAD_MUTEX_INITIALIZER;
static oaos_service_descriptor_t g_services[OAOS_SERVICE_COUNT];
static bool g_services_initialized[OAOS_SERVICE_COUNT] = {false};

// IPC state
static int g_ipc_server_socket = -1;
static pthread_t g_ipc_server_thread;

// Event system
typedef struct event_subscriber {
    oaos_system_event_t event;
    void (*callback)(const oaos_system_event_data_t*);
    struct event_subscriber* next;
} event_subscriber_t;

static event_subscriber_t* g_event_subscribers = NULL;
static pthread_mutex_t g_event_mutex = PTHREAD_MUTEX_INITIALIZER;

// Error tracking
static oaos_error_report_t g_error_reports[1000];
static size_t g_error_count = 0;
static pthread_mutex_t g_error_mutex = PTHREAD_MUTEX_INITIALIZER;

// Logging system
typedef struct log_entry {
    time_t timestamp;
    oaos_log_level_t level;
    char component[64];
    oaos_service_id_t service;
    char message[512];
} log_entry_t;

static log_entry_t g_log_entries[MAX_LOG_ENTRIES];
static size_t g_log_count = 0;
static size_t g_log_index = 0;
static oaos_log_level_t g_log_level = OAOS_LOG_LEVEL_INFO;
static pthread_mutex_t g_log_mutex = PTHREAD_MUTEX_INITIALIZER;
static FILE* g_log_file = NULL;

// Service definitions with dependencies
static const struct {
    oaos_service_id_t id;
    const char* name;
    const char* socket_path;
    oaos_service_priority_t priority;
    const char* dependencies[8];
} g_service_definitions[] = {
    {OAOS_SERVICE_INIT, "init", "/var/run/oaos/init.sock", 
     OAOS_SERVICE_PRIORITY_CRITICAL, {}},
    {OAOS_SERVICE_HAL, "hal", "/var/run/oaos/hal.sock", 
     OAOS_SERVICE_PRIORITY_CRITICAL, {"init"}},
    {OAOS_SERVICE_SECURITY_MANAGER, "security_manager", "/var/run/oaos/security_manager.sock", 
     OAOS_SERVICE_PRIORITY_HIGH, {"init", "hal"}},
    {OAOS_SERVICE_PRIVACY_MANAGER, "privacy_manager", "/tmp/oaos_privacy_manager", 
     OAOS_SERVICE_PRIORITY_HIGH, {"init", "security_manager"}},
    {OAOS_SERVICE_UPDATE_MANAGER, "update_manager", "/var/run/oaos/update_manager.sock", 
     OAOS_SERVICE_PRIORITY_HIGH, {"init", "security_manager"}},
    {OAOS_SERVICE_PACKAGE_MANAGER, "package_manager", "/var/run/oaos/package_manager.sock", 
     OAOS_SERVICE_PRIORITY_NORMAL, {"init", "security_manager", "privacy_manager"}},
    {OAOS_SERVICE_UI_FRAMEWORK, "ui_framework", "/var/run/oaos/ui_framework.sock", 
     OAOS_SERVICE_PRIORITY_NORMAL, {"init", "hal"}},
    {OAOS_SERVICE_NATIVE_API, "native_api", "/var/run/oaos/native_api.sock", 
     OAOS_SERVICE_PRIORITY_NORMAL, {"init", "ui_framework"}},
    {OAOS_SERVICE_MICROG, "microg", "/var/run/oaos/microg.sock", 
     OAOS_SERVICE_PRIORITY_NORMAL, {"init", "privacy_manager"}},
    {OAOS_SERVICE_COMPATIBILITY, "compatibility", "/var/run/oaos/compatibility.sock", 
     OAOS_SERVICE_PRIORITY_NORMAL, {"init", "microg", "security_manager"}},
    {OAOS_SERVICE_BACKUP, "backup", "/var/run/oaos/backup.sock", 
     OAOS_SERVICE_PRIORITY_NORMAL, {"init", "privacy_manager", "security_manager"}},
    {OAOS_SERVICE_PERFORMANCE, "performance", "/var/run/oaos/performance.sock", 
     OAOS_SERVICE_PRIORITY_NORMAL, {"init", "hal"}},
    {OAOS_SERVICE_LAUNCHER, "launcher", "/var/run/oaos/launcher.sock", 
     OAOS_SERVICE_PRIORITY_LOW, {"init", "ui_framework", "package_manager"}},
    {OAOS_SERVICE_SETTINGS, "settings", "/var/run/oaos/settings.sock", 
     OAOS_SERVICE_PRIORITY_LOW, {"init", "ui_framework", "privacy_manager"}},
    {OAOS_SERVICE_FILE_MANAGER, "file_manager", "/var/run/oaos/file_manager.sock", 
     OAOS_SERVICE_PRIORITY_LOW, {"init", "ui_framework", "privacy_manager"}},
    {OAOS_SERVICE_MIGRATION_TOOLS, "migration_tools", "/var/run/oaos/migration_tools.sock", 
     OAOS_SERVICE_PRIORITY_LOW, {"init", "privacy_manager", "backup"}}
};

// Function declarations
static void signal_handler(int sig);
static void* ipc_server_thread(void* arg);
static void* client_handler_thread(void* arg);
static int start_service(oaos_service_id_t service_id);
static int stop_service(oaos_service_id_t service_id);
static bool check_service_dependencies(oaos_service_id_t service_id);
static void* service_monitor_thread(void* arg);
static void handle_service_error(oaos_service_id_t service_id, const char* error_msg);
static void write_log_to_file(const log_entry_t* entry);

int main(int argc, char* argv[]) {
    printf("Starting Open Android OS System Integration Manager...\n");
    
    // Set up signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    signal(SIGCHLD, SIG_IGN); // Prevent zombie processes
    
    // Initialize system integration
    if (oaos_system_integration_init() != 0) {
        fprintf(stderr, "Failed to initialize System Integration Manager\n");
        return 1;
    }
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "SYSTEM_INTEGRATION", 
             "System Integration Manager started successfully");
    
    // Start all system services
    if (oaos_system_start_services() != 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "SYSTEM_INTEGRATION", 
                 "Failed to start system services");
        return 1;
    }
    
    // Publish system startup event
    oaos_event_publish(OAOS_EVENT_SYSTEM_STARTUP, NULL, 0);
    
    // Main service loop
    while (g_running) {
        sleep(5);
        
        // Check service health
        pthread_mutex_lock(&g_system_mutex);
        for (int i = 0; i < OAOS_SERVICE_COUNT; i++) {
            if (g_services_initialized[i]) {
                oaos_service_descriptor_t* service = &g_services[i];
                
                // Check heartbeat timeout
                time_t now = time(NULL);
                if (service->state == OAOS_SERVICE_STATE_RUNNING &&
                    (now - service->last_heartbeat) > HEARTBEAT_TIMEOUT_SECONDS) {
                    
                    oaos_log(OAOS_LOG_LEVEL_WARN, "SYSTEM_INTEGRATION",
                             "Service %s heartbeat timeout", service->name);
                    
                    if (service->auto_restart && 
                        service->restart_count < MAX_RESTART_ATTEMPTS) {
                        oaos_log(OAOS_LOG_LEVEL_INFO, "SYSTEM_INTEGRATION",
                                 "Attempting to restart service %s", service->name);
                        oaos_system_restart_service(service->id);
                    } else {
                        service->state = OAOS_SERVICE_STATE_ERROR;
                        handle_service_error(service->id, "Heartbeat timeout");
                    }
                }
            }
        }
        pthread_mutex_unlock(&g_system_mutex);
    }
    
    // Shutdown sequence
    oaos_log(OAOS_LOG_LEVEL_INFO, "SYSTEM_INTEGRATION", 
             "Shutting down System Integration Manager");
    
    oaos_event_publish(OAOS_EVENT_SYSTEM_SHUTDOWN, NULL, 0);
    oaos_system_stop_services();
    oaos_system_integration_cleanup();
    
    printf("System Integration Manager stopped\n");
    return 0;
}

static void signal_handler(int sig) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "SYSTEM_INTEGRATION", 
             "Received signal %d, initiating shutdown", sig);
    g_running = false;
}

int oaos_system_integration_init(void) {
    // Initialize logging first
    if (oaos_log_init() != 0) {
        fprintf(stderr, "Failed to initialize logging system\n");
        return -1;
    }
    
    // Initialize IPC system
    if (oaos_ipc_init() != 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "SYSTEM_INTEGRATION", 
                 "Failed to initialize IPC system");
        return -1;
    }
    
    // Initialize event system
    if (oaos_event_init() != 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "SYSTEM_INTEGRATION", 
                 "Failed to initialize event system");
        return -1;
    }
    
    // Initialize error handling
    if (oaos_error_init() != 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "SYSTEM_INTEGRATION", 
                 "Failed to initialize error handling");
        return -1;
    }
    
    // Initialize service descriptors
    for (int i = 0; i < OAOS_SERVICE_COUNT; i++) {
        memset(&g_services[i], 0, sizeof(oaos_service_descriptor_t));
        
        // Find service definition
        for (size_t j = 0; j < sizeof(g_service_definitions) / sizeof(g_service_definitions[0]); j++) {
            if (g_service_definitions[j].id == i) {
                g_services[i].id = g_service_definitions[j].id;
                strncpy(g_services[i].name, g_service_definitions[j].name, 
                       sizeof(g_services[i].name) - 1);
                strncpy(g_services[i].socket_path, g_service_definitions[j].socket_path, 
                       sizeof(g_services[i].socket_path) - 1);
                g_services[i].priority = g_service_definitions[j].priority;
                g_services[i].state = OAOS_SERVICE_STATE_STOPPED;
                g_services[i].auto_restart = true;
                
                // Copy dependencies
                for (int k = 0; k < 8 && g_service_definitions[j].dependencies[k]; k++) {
                    strncpy(g_services[i].dependencies[k], 
                           g_service_definitions[j].dependencies[k],
                           sizeof(g_services[i].dependencies[k]) - 1);
                    g_services[i].dependency_count++;
                }
                
                g_services_initialized[i] = true;
                break;
            }
        }
    }
    
    // Create necessary directories
    mkdir("/var/run/oaos", 0755);
    mkdir("/var/log/oaos", 0755);
    mkdir("/var/lib/oaos", 0755);
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "SYSTEM_INTEGRATION", 
             "System Integration Manager initialized");
    
    return 0;
}

void oaos_system_integration_cleanup(void) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "SYSTEM_INTEGRATION", 
             "Cleaning up System Integration Manager");
    
    oaos_ipc_cleanup();
    oaos_event_cleanup();
    oaos_error_cleanup();
    oaos_log_cleanup();
}

int oaos_system_start_services(void) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "SYSTEM_INTEGRATION", 
             "Starting system services in priority order");
    
    // Start services by priority
    for (int priority = OAOS_SERVICE_PRIORITY_CRITICAL; 
         priority <= OAOS_SERVICE_PRIORITY_LOW; priority++) {
        
        for (int i = 0; i < OAOS_SERVICE_COUNT; i++) {
            if (g_services_initialized[i] && 
                g_services[i].priority == priority &&
                g_services[i].state == OAOS_SERVICE_STATE_STOPPED) {
                
                // Check dependencies
                if (check_service_dependencies(i)) {
                    if (start_service(i) == 0) {
                        oaos_log(OAOS_LOG_LEVEL_INFO, "SYSTEM_INTEGRATION",
                                 "Started service: %s", g_services[i].name);
                        
                        // Wait a bit between service starts
                        usleep(500000); // 500ms
                    } else {
                        oaos_log(OAOS_LOG_LEVEL_ERROR, "SYSTEM_INTEGRATION",
                                 "Failed to start service: %s", g_services[i].name);
                    }
                } else {
                    oaos_log(OAOS_LOG_LEVEL_WARN, "SYSTEM_INTEGRATION",
                             "Service %s dependencies not met, skipping", 
                             g_services[i].name);
                }
            }
        }
        
        // Wait between priority levels
        if (priority < OAOS_SERVICE_PRIORITY_LOW) {
            sleep(2);
        }
    }
    
    return 0;
}

int oaos_system_stop_services(void) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "SYSTEM_INTEGRATION", 
             "Stopping system services in reverse priority order");
    
    // Stop services in reverse priority order
    for (int priority = OAOS_SERVICE_PRIORITY_LOW; 
         priority >= OAOS_SERVICE_PRIORITY_CRITICAL; priority--) {
        
        for (int i = 0; i < OAOS_SERVICE_COUNT; i++) {
            if (g_services_initialized[i] && 
                g_services[i].priority == priority &&
                g_services[i].state == OAOS_SERVICE_STATE_RUNNING) {
                
                if (stop_service(i) == 0) {
                    oaos_log(OAOS_LOG_LEVEL_INFO, "SYSTEM_INTEGRATION",
                             "Stopped service: %s", g_services[i].name);
                } else {
                    oaos_log(OAOS_LOG_LEVEL_ERROR, "SYSTEM_INTEGRATION",
                             "Failed to stop service: %s", g_services[i].name);
                }
            }
        }
        
        // Wait between priority levels
        if (priority > OAOS_SERVICE_PRIORITY_CRITICAL) {
            sleep(1);
        }
    }
    
    return 0;
}

static int start_service(oaos_service_id_t service_id) {
    if (service_id >= OAOS_SERVICE_COUNT || !g_services_initialized[service_id]) {
        return -1;
    }
    
    oaos_service_descriptor_t* service = &g_services[service_id];
    
    // Fork and exec the service
    pid_t pid = fork();
    if (pid == 0) {
        // Child process - exec the service
        char service_path[256];
        snprintf(service_path, sizeof(service_path), "/system/services/%s", service->name);
        
        execl(service_path, service->name, NULL);
        
        // If we get here, exec failed
        fprintf(stderr, "Failed to exec service %s: %s\n", 
                service->name, strerror(errno));
        exit(1);
    } else if (pid > 0) {
        // Parent process
        service->pid = pid;
        service->state = OAOS_SERVICE_STATE_STARTING;
        service->start_time = time(NULL);
        service->last_heartbeat = time(NULL);
        
        // Wait a moment for service to initialize
        sleep(1);
        
        // Check if service is still running
        if (kill(pid, 0) == 0) {
            service->state = OAOS_SERVICE_STATE_RUNNING;
            oaos_event_publish(OAOS_EVENT_SERVICE_STARTED, &service_id, sizeof(service_id));
            return 0;
        } else {
            service->state = OAOS_SERVICE_STATE_ERROR;
            return -1;
        }
    } else {
        // Fork failed
        return -1;
    }
}

static int stop_service(oaos_service_id_t service_id) {
    if (service_id >= OAOS_SERVICE_COUNT || !g_services_initialized[service_id]) {
        return -1;
    }
    
    oaos_service_descriptor_t* service = &g_services[service_id];
    
    if (service->pid > 0) {
        service->state = OAOS_SERVICE_STATE_STOPPING;
        
        // Send SIGTERM first
        kill(service->pid, SIGTERM);
        
        // Wait up to 10 seconds for graceful shutdown
        for (int i = 0; i < 10; i++) {
            if (kill(service->pid, 0) != 0) {
                // Process has exited
                break;
            }
            sleep(1);
        }
        
        // If still running, force kill
        if (kill(service->pid, 0) == 0) {
            kill(service->pid, SIGKILL);
            sleep(1);
        }
        
        service->pid = 0;
        service->state = OAOS_SERVICE_STATE_STOPPED;
        oaos_event_publish(OAOS_EVENT_SERVICE_STOPPED, &service_id, sizeof(service_id));
    }
    
    return 0;
}

static bool check_service_dependencies(oaos_service_id_t service_id) {
    if (service_id >= OAOS_SERVICE_COUNT || !g_services_initialized[service_id]) {
        return false;
    }
    
    oaos_service_descriptor_t* service = &g_services[service_id];
    
    // Check all dependencies are running
    for (size_t i = 0; i < service->dependency_count; i++) {
        oaos_service_id_t dep_id = oaos_service_string_to_id(service->dependencies[i]);
        if (dep_id == OAOS_SERVICE_COUNT || 
            g_services[dep_id].state != OAOS_SERVICE_STATE_RUNNING) {
            return false;
        }
    }
    
    return true;
}

int oaos_system_restart_service(oaos_service_id_t service_id) {
    pthread_mutex_lock(&g_system_mutex);
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "SYSTEM_INTEGRATION",
             "Restarting service: %s", g_services[service_id].name);
    
    g_services[service_id].restart_count++;
    
    if (stop_service(service_id) == 0) {
        sleep(2); // Wait before restart
        if (start_service(service_id) == 0) {
            pthread_mutex_unlock(&g_system_mutex);
            return 0;
        }
    }
    
    pthread_mutex_unlock(&g_system_mutex);
    return -1;
}

// Logging implementation
int oaos_log_init(void) {
    g_log_file = fopen(LOG_FILE_PATH, "a");
    if (!g_log_file) {
        fprintf(stderr, "Failed to open log file: %s\n", LOG_FILE_PATH);
        return -1;
    }
    
    // Also initialize syslog
    openlog("oaos", LOG_PID | LOG_CONS, LOG_DAEMON);
    
    return 0;
}

void oaos_log_cleanup(void) {
    if (g_log_file) {
        fclose(g_log_file);
        g_log_file = NULL;
    }
    closelog();
}

void oaos_log(oaos_log_level_t level, const char* component, const char* format, ...) {
    if (level < g_log_level) {
        return;
    }
    
    pthread_mutex_lock(&g_log_mutex);
    
    // Create log entry
    log_entry_t* entry = &g_log_entries[g_log_index];
    entry->timestamp = time(NULL);
    entry->level = level;
    entry->service = OAOS_SERVICE_COUNT; // Unknown service
    strncpy(entry->component, component, sizeof(entry->component) - 1);
    
    // Format message
    va_list args;
    va_start(args, format);
    vsnprintf(entry->message, sizeof(entry->message), format, args);
    va_end(args);
    
    // Write to file and syslog
    write_log_to_file(entry);
    
    // Update circular buffer
    g_log_index = (g_log_index + 1) % MAX_LOG_ENTRIES;
    if (g_log_count < MAX_LOG_ENTRIES) {
        g_log_count++;
    }
    
    pthread_mutex_unlock(&g_log_mutex);
}

static void write_log_to_file(const log_entry_t* entry) {
    if (!g_log_file) return;
    
    char timestamp_str[64];
    struct tm* tm_info = localtime(&entry->timestamp);
    strftime(timestamp_str, sizeof(timestamp_str), "%Y-%m-%d %H:%M:%S", tm_info);
    
    fprintf(g_log_file, "[%s] [%s] [%s] %s\n",
            timestamp_str,
            oaos_log_level_to_string(entry->level),
            entry->component,
            entry->message);
    
    fflush(g_log_file);
    
    // Also log to syslog for critical/error messages
    if (entry->level >= OAOS_LOG_LEVEL_ERROR) {
        int syslog_level = (entry->level == OAOS_LOG_LEVEL_FATAL) ? LOG_CRIT : LOG_ERR;
        syslog(syslog_level, "[%s] %s", entry->component, entry->message);
    }
}

// IPC Framework Implementation
int oaos_ipc_init(void) {
    // Create IPC server socket
    g_ipc_server_socket = socket(AF_UNIX, SOCK_STREAM, 0);
    if (g_ipc_server_socket < 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC", "Failed to create server socket");
        return -1;
    }
    
    // Remove existing socket file
    unlink(SYSTEM_INTEGRATION_SOCKET);
    
    // Bind socket
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SYSTEM_INTEGRATION_SOCKET, sizeof(addr.sun_path) - 1);
    
    if (bind(g_ipc_server_socket, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC", "Failed to bind server socket");
        close(g_ipc_server_socket);
        return -1;
    }
    
    // Listen for connections
    if (listen(g_ipc_server_socket, MAX_CLIENTS) < 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC", "Failed to listen on server socket");
        close(g_ipc_server_socket);
        return -1;
    }
    
    // Start IPC server thread
    if (pthread_create(&g_ipc_server_thread, NULL, ipc_server_thread, NULL) != 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC", "Failed to create IPC server thread");
        close(g_ipc_server_socket);
        return -1;
    }
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "IPC", "IPC framework initialized");
    return 0;
}

void oaos_ipc_cleanup(void) {
    if (g_ipc_server_socket >= 0) {
        close(g_ipc_server_socket);
        g_ipc_server_socket = -1;
    }
    
    pthread_cancel(g_ipc_server_thread);
    pthread_join(g_ipc_server_thread, NULL);
    
    unlink(SYSTEM_INTEGRATION_SOCKET);
    oaos_log(OAOS_LOG_LEVEL_INFO, "IPC", "IPC framework cleaned up");
}

static void* ipc_server_thread(void* arg) {
    (void)arg;
    
    while (g_running) {
        int client_socket = accept(g_ipc_server_socket, NULL, NULL);
        if (client_socket < 0) {
            if (g_running) {
                oaos_log(OAOS_LOG_LEVEL_WARN, "IPC", "Failed to accept client connection");
            }
            continue;
        }
        
        // Create thread to handle client
        pthread_t client_thread;
        int* socket_ptr = malloc(sizeof(int));
        *socket_ptr = client_socket;
        
        if (pthread_create(&client_thread, NULL, client_handler_thread, socket_ptr) != 0) {
            oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC", "Failed to create client handler thread");
            close(client_socket);
            free(socket_ptr);
        } else {
            pthread_detach(client_thread);
        }
    }
    
    return NULL;
}

static void* client_handler_thread(void* arg) {
    int client_socket = *(int*)arg;
    free(arg);
    
    oaos_log(OAOS_LOG_LEVEL_DEBUG, "IPC", "Client connected");
    
    while (g_running) {
        // Read message header
        oaos_ipc_message_t header;
        ssize_t bytes_read = recv(client_socket, &header, sizeof(header), 0);
        
        if (bytes_read <= 0) {
            break; // Client disconnected
        }
        
        // Read payload if present
        char* payload = NULL;
        if (header.payload_size > 0) {
            payload = malloc(header.payload_size);
            if (!payload) {
                oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC", "Failed to allocate payload memory");
                break;
            }
            
            bytes_read = recv(client_socket, payload, header.payload_size, 0);
            if (bytes_read != (ssize_t)header.payload_size) {
                free(payload);
                break;
            }
        }
        
        // Process message based on type
        switch (header.type) {
            case OAOS_IPC_MSG_HEALTH_CHECK:
                // Respond with system health
                oaos_system_health_t health = oaos_system_get_health();
                send(client_socket, &health, sizeof(health), 0);
                break;
                
            case OAOS_IPC_MSG_SERVICE_QUERY:
                if (header.destination < OAOS_SERVICE_COUNT) {
                    oaos_service_descriptor_t* desc = &g_services[header.destination];
                    send(client_socket, desc, sizeof(*desc), 0);
                }
                break;
                
            case OAOS_IPC_MSG_ERROR_REPORT:
                if (payload) {
                    oaos_error_report_t* error = (oaos_error_report_t*)payload;
                    handle_service_error(error->service, error->error_message);
                }
                break;
                
            default:
                oaos_log(OAOS_LOG_LEVEL_WARN, "IPC", "Unknown message type: %d", header.type);
                break;
        }
        
        if (payload) {
            free(payload);
        }
    }
    
    close(client_socket);
    oaos_log(OAOS_LOG_LEVEL_DEBUG, "IPC", "Client disconnected");
    return NULL;
}

// Event System Implementation
int oaos_event_init(void) {
    pthread_mutex_init(&g_event_mutex, NULL);
    oaos_log(OAOS_LOG_LEVEL_INFO, "EVENT", "Event system initialized");
    return 0;
}

void oaos_event_cleanup(void) {
    pthread_mutex_lock(&g_event_mutex);
    
    // Free all event subscribers
    event_subscriber_t* current = g_event_subscribers;
    while (current) {
        event_subscriber_t* next = current->next;
        free(current);
        current = next;
    }
    g_event_subscribers = NULL;
    
    pthread_mutex_unlock(&g_event_mutex);
    pthread_mutex_destroy(&g_event_mutex);
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "EVENT", "Event system cleaned up");
}

int oaos_event_publish(oaos_system_event_t event, const void* data, size_t data_size) {
    pthread_mutex_lock(&g_event_mutex);
    
    oaos_log(OAOS_LOG_LEVEL_DEBUG, "EVENT", "Publishing event: %d", event);
    
    // Create event data structure
    size_t total_size = sizeof(oaos_system_event_data_t) + data_size;
    oaos_system_event_data_t* event_data = malloc(total_size);
    if (!event_data) {
        pthread_mutex_unlock(&g_event_mutex);
        return -1;
    }
    
    event_data->type = event;
    event_data->source = OAOS_SERVICE_COUNT; // System integration manager
    event_data->timestamp = time(NULL);
    event_data->data_size = data_size;
    
    if (data && data_size > 0) {
        memcpy(event_data->data, data, data_size);
    }
    
    // Notify all subscribers
    event_subscriber_t* subscriber = g_event_subscribers;
    while (subscriber) {
        if (subscriber->event == event && subscriber->callback) {
            subscriber->callback(event_data);
        }
        subscriber = subscriber->next;
    }
    
    free(event_data);
    pthread_mutex_unlock(&g_event_mutex);
    return 0;
}

int oaos_event_subscribe(oaos_system_event_t event, void (*callback)(const oaos_system_event_data_t*)) {
    if (!callback) return -1;
    
    pthread_mutex_lock(&g_event_mutex);
    
    // Create new subscriber
    event_subscriber_t* subscriber = malloc(sizeof(event_subscriber_t));
    if (!subscriber) {
        pthread_mutex_unlock(&g_event_mutex);
        return -1;
    }
    
    subscriber->event = event;
    subscriber->callback = callback;
    subscriber->next = g_event_subscribers;
    g_event_subscribers = subscriber;
    
    pthread_mutex_unlock(&g_event_mutex);
    
    oaos_log(OAOS_LOG_LEVEL_DEBUG, "EVENT", "Subscribed to event: %d", event);
    return 0;
}

// Error Handling Implementation
int oaos_error_init(void) {
    pthread_mutex_init(&g_error_mutex, NULL);
    memset(g_error_reports, 0, sizeof(g_error_reports));
    g_error_count = 0;
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "ERROR", "Error handling system initialized");
    return 0;
}

void oaos_error_cleanup(void) {
    pthread_mutex_destroy(&g_error_mutex);
    oaos_log(OAOS_LOG_LEVEL_INFO, "ERROR", "Error handling system cleaned up");
}

int oaos_error_report(oaos_service_id_t service, int error_code, 
                     const char* error_message, const char* stack_trace) {
    pthread_mutex_lock(&g_error_mutex);
    
    // Add error report to circular buffer
    size_t index = g_error_count % 1000;
    oaos_error_report_t* report = &g_error_reports[index];
    
    report->service = service;
    report->timestamp = time(NULL);
    report->error_code = error_code;
    report->recovery_attempted = false;
    report->recovery_successful = false;
    
    strncpy(report->error_message, error_message ? error_message : "Unknown error", 
            sizeof(report->error_message) - 1);
    strncpy(report->stack_trace, stack_trace ? stack_trace : "No stack trace", 
            sizeof(report->stack_trace) - 1);
    
    g_error_count++;
    
    pthread_mutex_unlock(&g_error_mutex);
    
    oaos_log(OAOS_LOG_LEVEL_ERROR, "ERROR", 
             "Error reported from service %s: %s", 
             oaos_service_id_to_string(service), error_message);
    
    // Publish error event
    oaos_event_publish(OAOS_EVENT_SERVICE_ERROR, &service, sizeof(service));
    
    return 0;
}

static void handle_service_error(oaos_service_id_t service_id, const char* error_msg) {
    oaos_error_report(service_id, -1, error_msg, NULL);
    
    // Attempt recovery if auto-restart is enabled
    if (service_id < OAOS_SERVICE_COUNT && g_services[service_id].auto_restart) {
        oaos_error_attempt_recovery(service_id);
    }
}

int oaos_error_attempt_recovery(oaos_service_id_t service) {
    if (service >= OAOS_SERVICE_COUNT) return -1;
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "ERROR", 
             "Attempting recovery for service: %s", oaos_service_id_to_string(service));
    
    // Mark recovery attempt
    pthread_mutex_lock(&g_error_mutex);
    if (g_error_count > 0) {
        size_t index = (g_error_count - 1) % 1000;
        g_error_reports[index].recovery_attempted = true;
    }
    pthread_mutex_unlock(&g_error_mutex);
    
    // Try to restart the service
    int result = oaos_system_restart_service(service);
    
    // Update recovery status
    pthread_mutex_lock(&g_error_mutex);
    if (g_error_count > 0) {
        size_t index = (g_error_count - 1) % 1000;
        g_error_reports[index].recovery_successful = (result == 0);
    }
    pthread_mutex_unlock(&g_error_mutex);
    
    return result;
}

// System Health Implementation
oaos_system_health_t oaos_system_get_health(void) {
    oaos_system_health_t health;
    memset(&health, 0, sizeof(health));
    
    pthread_mutex_lock(&g_system_mutex);
    
    // Count service states
    for (int i = 0; i < OAOS_SERVICE_COUNT; i++) {
        if (g_services_initialized[i]) {
            health.total_services++;
            if (g_services[i].state == OAOS_SERVICE_STATE_RUNNING) {
                health.running_services++;
            } else if (g_services[i].state == OAOS_SERVICE_STATE_ERROR) {
                health.error_services++;
            }
        }
    }
    
    pthread_mutex_unlock(&g_system_mutex);
    
    // System is healthy if most services are running and no critical services are in error
    health.system_healthy = (health.error_services == 0) && 
                           (health.running_services >= health.total_services * 0.8);
    
    // Get system resource information (simplified)
    FILE* meminfo = fopen("/proc/meminfo", "r");
    if (meminfo) {
        char line[256];
        while (fgets(line, sizeof(line), meminfo)) {
            if (strncmp(line, "MemTotal:", 9) == 0) {
                sscanf(line, "MemTotal: %lu kB", &health.total_memory_kb);
            } else if (strncmp(line, "MemAvailable:", 13) == 0) {
                sscanf(line, "MemAvailable: %lu kB", &health.available_memory_kb);
            }
        }
        fclose(meminfo);
    }
    
    // Get uptime
    FILE* uptime_file = fopen("/proc/uptime", "r");
    if (uptime_file) {
        double uptime_seconds;
        fscanf(uptime_file, "%lf", &uptime_seconds);
        health.uptime_seconds = (time_t)uptime_seconds;
        fclose(uptime_file);
    }
    
    // Count recent errors (last 24 hours)
    pthread_mutex_lock(&g_error_mutex);
    time_t now = time(NULL);
    time_t day_ago = now - (24 * 60 * 60);
    
    for (size_t i = 0; i < g_error_count && i < 1000; i++) {
        if (g_error_reports[i].timestamp >= day_ago) {
            health.total_errors_24h++;
        }
    }
    pthread_mutex_unlock(&g_error_mutex);
    
    return health;
}

// Service Management Implementation
int oaos_service_send_heartbeat(oaos_service_id_t service_id) {
    if (service_id >= OAOS_SERVICE_COUNT || !g_services_initialized[service_id]) {
        return -1;
    }
    
    pthread_mutex_lock(&g_system_mutex);
    g_services[service_id].last_heartbeat = time(NULL);
    pthread_mutex_unlock(&g_system_mutex);
    
    return 0;
}

oaos_service_descriptor_t* oaos_service_get_descriptor(oaos_service_id_t service_id) {
    if (service_id >= OAOS_SERVICE_COUNT || !g_services_initialized[service_id]) {
        return NULL;
    }
    return &g_services[service_id];
}

oaos_service_state_t oaos_service_get_state(oaos_service_id_t service_id) {
    if (service_id >= OAOS_SERVICE_COUNT || !g_services_initialized[service_id]) {
        return OAOS_SERVICE_STATE_ERROR;
    }
    return g_services[service_id].state;
}

// Utility functions
const char* oaos_service_id_to_string(oaos_service_id_t id) {
    if (id >= OAOS_SERVICE_COUNT) return "unknown";
    return g_services[id].name;
}

oaos_service_id_t oaos_service_string_to_id(const char* name) {
    for (int i = 0; i < OAOS_SERVICE_COUNT; i++) {
        if (g_services_initialized[i] && strcmp(g_services[i].name, name) == 0) {
            return i;
        }
    }
    return OAOS_SERVICE_COUNT; // Invalid ID
}

const char* oaos_service_state_to_string(oaos_service_state_t state) {
    switch (state) {
        case OAOS_SERVICE_STATE_STOPPED: return "stopped";
        case OAOS_SERVICE_STATE_STARTING: return "starting";
        case OAOS_SERVICE_STATE_RUNNING: return "running";
        case OAOS_SERVICE_STATE_STOPPING: return "stopping";
        case OAOS_SERVICE_STATE_ERROR: return "error";
        case OAOS_SERVICE_STATE_RECOVERY: return "recovery";
        default: return "unknown";
    }
}

const char* oaos_log_level_to_string(oaos_log_level_t level) {
    switch (level) {
        case OAOS_LOG_LEVEL_TRACE: return "TRACE";
        case OAOS_LOG_LEVEL_DEBUG: return "DEBUG";
        case OAOS_LOG_LEVEL_INFO: return "INFO";
        case OAOS_LOG_LEVEL_WARN: return "WARN";
        case OAOS_LOG_LEVEL_ERROR: return "ERROR";
        case OAOS_LOG_LEVEL_FATAL: return "FATAL";
        default: return "UNKNOWN";
    }
}