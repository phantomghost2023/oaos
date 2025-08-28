/*
 * Open Android OS IPC Framework Implementation
 * 
 * Provides inter-process communication between all system services
 * using Unix domain sockets with message queuing and routing.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <errno.h>
#include <poll.h>
#include <time.h>

#include "oaos/system_integration.h"

#define IPC_SERVER_SOCKET "/var/run/oaos/ipc_server.sock"
#define MAX_IPC_CLIENTS 64
#define MAX_MESSAGE_QUEUE_SIZE 1000
#define IPC_TIMEOUT_MS 5000

// IPC client connection
typedef struct ipc_client {
    int socket_fd;
    oaos_service_id_t service_id;
    time_t last_activity;
    bool authenticated;
    struct ipc_client* next;
} ipc_client_t;

// Message queue entry
typedef struct message_queue_entry {
    oaos_ipc_message_t* message;
    time_t timestamp;
    int retry_count;
    struct message_queue_entry* next;
} message_queue_entry_t;

// Global IPC state
static int g_ipc_server_socket = -1;
static pthread_t g_ipc_server_thread;
static ipc_client_t* g_ipc_clients = NULL;
static pthread_mutex_t g_ipc_clients_mutex = PTHREAD_MUTEX_INITIALIZER;

static message_queue_entry_t* g_message_queue = NULL;
static size_t g_message_queue_size = 0;
static pthread_mutex_t g_message_queue_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_message_queue_cond = PTHREAD_COND_INITIALIZER;

static pthread_t g_message_processor_thread;
static volatile bool g_ipc_running = false;

// Function declarations
static void* ipc_server_thread_func(void* arg);
static void* ipc_client_handler_thread(void* arg);
static void* message_processor_thread_func(void* arg);
static int handle_ipc_message(ipc_client_t* client, const oaos_ipc_message_t* message);
static int route_message_to_service(const oaos_ipc_message_t* message);
static int queue_message(const oaos_ipc_message_t* message);
static ipc_client_t* find_client_by_service(oaos_service_id_t service_id);
static void cleanup_client(ipc_client_t* client);

int oaos_ipc_init(void) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "IPC_FRAMEWORK", "Initializing IPC framework");
    
    // Create server socket
    g_ipc_server_socket = socket(AF_UNIX, SOCK_STREAM, 0);
    if (g_ipc_server_socket < 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC_FRAMEWORK", 
                 "Failed to create IPC server socket: %s", strerror(errno));
        return -1;
    }
    
    // Remove existing socket file
    unlink(IPC_SERVER_SOCKET);
    
    // Bind socket
    struct sockaddr_un server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, IPC_SERVER_SOCKET, sizeof(server_addr.sun_path) - 1);
    
    if (bind(g_ipc_server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC_FRAMEWORK", 
                 "Failed to bind IPC server socket: %s", strerror(errno));
        close(g_ipc_server_socket);
        return -1;
    }
    
    // Listen for connections
    if (listen(g_ipc_server_socket, MAX_IPC_CLIENTS) < 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC_FRAMEWORK", 
                 "Failed to listen on IPC server socket: %s", strerror(errno));
        close(g_ipc_server_socket);
        unlink(IPC_SERVER_SOCKET);
        return -1;
    }
    
    g_ipc_running = true;
    
    // Start server thread
    if (pthread_create(&g_ipc_server_thread, NULL, ipc_server_thread_func, NULL) != 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC_FRAMEWORK", 
                 "Failed to create IPC server thread");
        close(g_ipc_server_socket);
        unlink(IPC_SERVER_SOCKET);
        return -1;
    }
    
    // Start message processor thread
    if (pthread_create(&g_message_processor_thread, NULL, message_processor_thread_func, NULL) != 0) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC_FRAMEWORK", 
                 "Failed to create message processor thread");
        g_ipc_running = false;
        pthread_join(g_ipc_server_thread, NULL);
        close(g_ipc_server_socket);
        unlink(IPC_SERVER_SOCKET);
        return -1;
    }
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "IPC_FRAMEWORK", "IPC framework initialized successfully");
    return 0;
}

void oaos_ipc_cleanup(void) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "IPC_FRAMEWORK", "Cleaning up IPC framework");
    
    g_ipc_running = false;
    
    // Close server socket to wake up accept()
    if (g_ipc_server_socket >= 0) {
        close(g_ipc_server_socket);
        unlink(IPC_SERVER_SOCKET);
    }
    
    // Wake up message processor
    pthread_cond_broadcast(&g_message_queue_cond);
    
    // Wait for threads to finish
    pthread_join(g_ipc_server_thread, NULL);
    pthread_join(g_message_processor_thread, NULL);
    
    // Cleanup clients
    pthread_mutex_lock(&g_ipc_clients_mutex);
    ipc_client_t* client = g_ipc_clients;
    while (client) {
        ipc_client_t* next = client->next;
        cleanup_client(client);
        client = next;
    }
    g_ipc_clients = NULL;
    pthread_mutex_unlock(&g_ipc_clients_mutex);
    
    // Cleanup message queue
    pthread_mutex_lock(&g_message_queue_mutex);
    message_queue_entry_t* entry = g_message_queue;
    while (entry) {
        message_queue_entry_t* next = entry->next;
        free(entry->message);
        free(entry);
        entry = next;
    }
    g_message_queue = NULL;
    g_message_queue_size = 0;
    pthread_mutex_unlock(&g_message_queue_mutex);
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "IPC_FRAMEWORK", "IPC framework cleanup completed");
}

static void* ipc_server_thread_func(void* arg) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "IPC_FRAMEWORK", "IPC server thread started");
    
    while (g_ipc_running) {
        struct sockaddr_un client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        int client_socket = accept(g_ipc_server_socket, 
                                  (struct sockaddr*)&client_addr, &client_len);
        
        if (client_socket < 0) {
            if (g_ipc_running) {
                oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC_FRAMEWORK", 
                         "Failed to accept IPC client: %s", strerror(errno));
            }
            continue;
        }
        
        // Create client structure
        ipc_client_t* client = malloc(sizeof(ipc_client_t));
        if (!client) {
            close(client_socket);
            continue;
        }
        
        client->socket_fd = client_socket;
        client->service_id = OAOS_SERVICE_COUNT; // Unknown initially
        client->last_activity = time(NULL);
        client->authenticated = false;
        client->next = NULL;
        
        // Add to client list
        pthread_mutex_lock(&g_ipc_clients_mutex);
        client->next = g_ipc_clients;
        g_ipc_clients = client;
        pthread_mutex_unlock(&g_ipc_clients_mutex);
        
        // Create thread to handle this client
        pthread_t client_thread;
        if (pthread_create(&client_thread, NULL, ipc_client_handler_thread, client) != 0) {
            oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC_FRAMEWORK", 
                     "Failed to create client handler thread");
            cleanup_client(client);
        } else {
            pthread_detach(client_thread);
        }
    }
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "IPC_FRAMEWORK", "IPC server thread stopped");
    return NULL;
}

static void* ipc_client_handler_thread(void* arg) {
    ipc_client_t* client = (ipc_client_t*)arg;
    char buffer[8192];
    
    oaos_log(OAOS_LOG_LEVEL_DEBUG, "IPC_FRAMEWORK", 
             "Client handler thread started for socket %d", client->socket_fd);
    
    while (g_ipc_running) {
        // Use poll to check for data with timeout
        struct pollfd pfd;
        pfd.fd = client->socket_fd;
        pfd.events = POLLIN;
        
        int poll_result = poll(&pfd, 1, 1000); // 1 second timeout
        
        if (poll_result < 0) {
            if (errno != EINTR) {
                oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC_FRAMEWORK", 
                         "Poll error on client socket: %s", strerror(errno));
                break;
            }
            continue;
        }
        
        if (poll_result == 0) {
            // Timeout - check if client is still alive
            time_t now = time(NULL);
            if ((now - client->last_activity) > 60) { // 60 second timeout
                oaos_log(OAOS_LOG_LEVEL_WARN, "IPC_FRAMEWORK", 
                         "Client timeout, disconnecting");
                break;
            }
            continue;
        }
        
        // Data available
        ssize_t bytes_received = recv(client->socket_fd, buffer, sizeof(buffer), 0);
        
        if (bytes_received <= 0) {
            if (bytes_received < 0) {
                oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC_FRAMEWORK", 
                         "Error receiving from client: %s", strerror(errno));
            }
            break;
        }
        
        client->last_activity = time(NULL);
        
        // Process received messages
        size_t offset = 0;
        while (offset + sizeof(oaos_ipc_message_t) <= bytes_received) {
            oaos_ipc_message_t* message = (oaos_ipc_message_t*)(buffer + offset);
            
            // Validate message
            if (offset + sizeof(oaos_ipc_message_t) + message->payload_size > bytes_received) {
                oaos_log(OAOS_LOG_LEVEL_WARN, "IPC_FRAMEWORK", 
                         "Invalid message size from client");
                break;
            }
            
            // Handle message
            if (handle_ipc_message(client, message) != 0) {
                oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC_FRAMEWORK", 
                         "Failed to handle IPC message");
            }
            
            offset += sizeof(oaos_ipc_message_t) + message->payload_size;
        }
    }
    
    oaos_log(OAOS_LOG_LEVEL_DEBUG, "IPC_FRAMEWORK", 
             "Client handler thread stopping for socket %d", client->socket_fd);
    
    cleanup_client(client);
    return NULL;
}

static int handle_ipc_message(ipc_client_t* client, const oaos_ipc_message_t* message) {
    switch (message->type) {
        case OAOS_IPC_MSG_SERVICE_REGISTER: {
            // Service registration
            if (message->payload_size >= sizeof(oaos_service_id_t)) {
                oaos_service_id_t service_id = *(oaos_service_id_t*)message->payload;
                client->service_id = service_id;
                client->authenticated = true;
                
                oaos_log(OAOS_LOG_LEVEL_INFO, "IPC_FRAMEWORK", 
                         "Service %s registered", oaos_service_id_to_string(service_id));
                
                // Send acknowledgment
                oaos_ipc_message_t response;
                memset(&response, 0, sizeof(response));
                response.type = OAOS_IPC_MSG_SERVICE_RESPONSE;
                response.source = OAOS_SERVICE_COUNT; // System
                response.destination = service_id;
                response.sequence_id = message->sequence_id;
                response.payload_size = 0;
                
                send(client->socket_fd, &response, sizeof(response), 0);
            }
            break;
        }
        
        case OAOS_IPC_MSG_SERVICE_CALL: {
            // Route message to destination service
            if (route_message_to_service(message) != 0) {
                // If routing fails, queue the message
                queue_message(message);
            }
            break;
        }
        
        case OAOS_IPC_MSG_HEALTH_CHECK: {
            // Health check response
            oaos_service_send_heartbeat(client->service_id);
            break;
        }
        
        case OAOS_IPC_MSG_EVENT_PUBLISH: {
            // Event publication - broadcast to subscribers
            if (message->payload_size >= sizeof(oaos_system_event_t)) {
                oaos_system_event_t event = *(oaos_system_event_t*)message->payload;
                const void* event_data = message->payload + sizeof(oaos_system_event_t);
                size_t event_data_size = message->payload_size - sizeof(oaos_system_event_t);
                
                oaos_event_publish(event, event_data, event_data_size);
            }
            break;
        }
        
        case OAOS_IPC_MSG_ERROR_REPORT: {
            // Error report from service
            if (message->payload_size >= sizeof(oaos_error_report_t)) {
                oaos_error_report_t* error = (oaos_error_report_t*)message->payload;
                oaos_error_report(error->service, error->error_code, 
                                 error->error_message, error->stack_trace);
            }
            break;
        }
        
        default:
            oaos_log(OAOS_LOG_LEVEL_WARN, "IPC_FRAMEWORK", 
                     "Unknown IPC message type: %d", message->type);
            return -1;
    }
    
    return 0;
}

static int route_message_to_service(const oaos_ipc_message_t* message) {
    ipc_client_t* target_client = find_client_by_service(message->destination);
    
    if (!target_client) {
        oaos_log(OAOS_LOG_LEVEL_WARN, "IPC_FRAMEWORK", 
                 "Target service %s not connected", 
                 oaos_service_id_to_string(message->destination));
        return -1;
    }
    
    // Send message to target service
    size_t total_size = sizeof(oaos_ipc_message_t) + message->payload_size;
    ssize_t bytes_sent = send(target_client->socket_fd, message, total_size, 0);
    
    if (bytes_sent != total_size) {
        oaos_log(OAOS_LOG_LEVEL_ERROR, "IPC_FRAMEWORK", 
                 "Failed to send message to service %s", 
                 oaos_service_id_to_string(message->destination));
        return -1;
    }
    
    return 0;
}

static int queue_message(const oaos_ipc_message_t* message) {
    pthread_mutex_lock(&g_message_queue_mutex);
    
    if (g_message_queue_size >= MAX_MESSAGE_QUEUE_SIZE) {
        oaos_log(OAOS_LOG_LEVEL_WARN, "IPC_FRAMEWORK", 
                 "Message queue full, dropping message");
        pthread_mutex_unlock(&g_message_queue_mutex);
        return -1;
    }
    
    // Create queue entry
    message_queue_entry_t* entry = malloc(sizeof(message_queue_entry_t));
    if (!entry) {
        pthread_mutex_unlock(&g_message_queue_mutex);
        return -1;
    }
    
    // Copy message
    size_t message_size = sizeof(oaos_ipc_message_t) + message->payload_size;
    entry->message = malloc(message_size);
    if (!entry->message) {
        free(entry);
        pthread_mutex_unlock(&g_message_queue_mutex);
        return -1;
    }
    
    memcpy(entry->message, message, message_size);
    entry->timestamp = time(NULL);
    entry->retry_count = 0;
    entry->next = NULL;
    
    // Add to queue
    if (!g_message_queue) {
        g_message_queue = entry;
    } else {
        message_queue_entry_t* last = g_message_queue;
        while (last->next) {
            last = last->next;
        }
        last->next = entry;
    }
    
    g_message_queue_size++;
    pthread_cond_signal(&g_message_queue_cond);
    pthread_mutex_unlock(&g_message_queue_mutex);
    
    return 0;
}

static void* message_processor_thread_func(void* arg) {
    oaos_log(OAOS_LOG_LEVEL_INFO, "IPC_FRAMEWORK", "Message processor thread started");
    
    while (g_ipc_running) {
        pthread_mutex_lock(&g_message_queue_mutex);
        
        // Wait for messages or timeout
        struct timespec timeout;
        clock_gettime(CLOCK_REALTIME, &timeout);
        timeout.tv_sec += 5; // 5 second timeout
        
        while (g_message_queue == NULL && g_ipc_running) {
            pthread_cond_timedwait(&g_message_queue_cond, &g_message_queue_mutex, &timeout);
        }
        
        if (!g_ipc_running) {
            pthread_mutex_unlock(&g_message_queue_mutex);
            break;
        }
        
        // Process queued messages
        message_queue_entry_t* entry = g_message_queue;
        if (entry) {
            g_message_queue = entry->next;
            g_message_queue_size--;
        }
        
        pthread_mutex_unlock(&g_message_queue_mutex);
        
        if (entry) {
            // Try to route the message again
            if (route_message_to_service(entry->message) == 0) {
                // Success - free the entry
                free(entry->message);
                free(entry);
            } else {
                // Failed - check if we should retry
                entry->retry_count++;
                time_t now = time(NULL);
                
                if (entry->retry_count < 3 && (now - entry->timestamp) < 300) {
                    // Retry - put back in queue
                    queue_message(entry->message);
                }
                
                // Free the entry
                free(entry->message);
                free(entry);
            }
        }
    }
    
    oaos_log(OAOS_LOG_LEVEL_INFO, "IPC_FRAMEWORK", "Message processor thread stopped");
    return NULL;
}

static ipc_client_t* find_client_by_service(oaos_service_id_t service_id) {
    pthread_mutex_lock(&g_ipc_clients_mutex);
    
    ipc_client_t* client = g_ipc_clients;
    while (client) {
        if (client->service_id == service_id && client->authenticated) {
            pthread_mutex_unlock(&g_ipc_clients_mutex);
            return client;
        }
        client = client->next;
    }
    
    pthread_mutex_unlock(&g_ipc_clients_mutex);
    return NULL;
}

static void cleanup_client(ipc_client_t* client) {
    if (!client) return;
    
    // Remove from client list
    pthread_mutex_lock(&g_ipc_clients_mutex);
    
    if (g_ipc_clients == client) {
        g_ipc_clients = client->next;
    } else {
        ipc_client_t* prev = g_ipc_clients;
        while (prev && prev->next != client) {
            prev = prev->next;
        }
        if (prev) {
            prev->next = client->next;
        }
    }
    
    pthread_mutex_unlock(&g_ipc_clients_mutex);
    
    // Close socket and free memory
    if (client->socket_fd >= 0) {
        close(client->socket_fd);
    }
    
    if (client->service_id != OAOS_SERVICE_COUNT) {
        oaos_log(OAOS_LOG_LEVEL_INFO, "IPC_FRAMEWORK", 
                 "Service %s disconnected", oaos_service_id_to_string(client->service_id));
    }
    
    free(client);
}

// Public API implementations
int oaos_ipc_send_message(const oaos_ipc_message_t* message) {
    return route_message_to_service(message);
}

int oaos_ipc_call_service(oaos_service_id_t service, const void* request, 
                         size_t request_size, void** response, size_t* response_size) {
    // Create IPC message
    size_t message_size = sizeof(oaos_ipc_message_t) + request_size;
    oaos_ipc_message_t* message = malloc(message_size);
    if (!message) {
        return -1;
    }
    
    message->type = OAOS_IPC_MSG_SERVICE_CALL;
    message->source = OAOS_SERVICE_COUNT; // System
    message->destination = service;
    message->sequence_id = (uint32_t)time(NULL); // Simple sequence ID
    message->payload_size = request_size;
    
    if (request_size > 0) {
        memcpy(message->payload, request, request_size);
    }
    
    int result = route_message_to_service(message);
    
    // TODO: Implement response waiting mechanism
    // For now, just return success if message was sent
    
    free(message);
    return result;
}