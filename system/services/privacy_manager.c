#include "oaos/privacy.h"
#include "oaos/common.h"
#include "oaos/system.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <pthread.h>

#define PRIVACY_SOCKET_PATH "/tmp/oaos_privacy_manager"
#define MAX_CLIENTS 32

// Privacy Manager service state
static struct {
    bool running;
    int server_socket;
    pthread_t server_thread;
    pthread_mutex_t clients_mutex;
    int client_sockets[MAX_CLIENTS];
    size_t client_count;
} g_service_state = { .running = false };

// Message types for IPC
typedef enum {
    PRIVACY_MSG_CHECK_PERMISSION = 1,
    PRIVACY_MSG_REQUEST_PERMISSION = 2,
    PRIVACY_MSG_GRANT_PERMISSION = 3,
    PRIVACY_MSG_REVOKE_PERMISSION = 4,
    PRIVACY_MSG_LOG_ACCESS = 5,
    PRIVACY_MSG_GET_SETTINGS = 6,
    PRIVACY_MSG_SET_SETTINGS = 7,
    PRIVACY_MSG_GET_DASHBOARD = 8
} privacy_msg_type_t;

// IPC message structure
typedef struct {
    privacy_msg_type_t type;
    size_t data_size;
    char data[];
} privacy_ipc_message_t;

// Response structure
typedef struct {
    oaos_result_t result;
    size_t data_size;
    char data[];
} privacy_ipc_response_t;

static void handle_client_message(int client_socket, const privacy_ipc_message_t* msg)
{
    privacy_ipc_response_t* response = NULL;
    size_t response_size = sizeof(privacy_ipc_response_t);
    oaos_result_t result = OAOS_ERROR_NOT_IMPLEMENTED;
    
    switch (msg->type) {
        case PRIVACY_MSG_CHECK_PERMISSION: {
            if (msg->data_size >= sizeof(oaos_app_id_t) + sizeof(oaos_permission_type_t)) {
                oaos_app_id_t* app_id = (oaos_app_id_t*)msg->data;
                oaos_permission_type_t* permission = (oaos_permission_type_t*)(msg->data + sizeof(oaos_app_id_t));
                
                oaos_permission_state_t state;
                result = oaos_privacy_check_permission(app_id, *permission, &state);
                
                if (result == OAOS_SUCCESS) {
                    response_size += sizeof(oaos_permission_state_t);
                    response = malloc(response_size);
                    if (response) {
                        response->result = result;
                        response->data_size = sizeof(oaos_permission_state_t);
                        memcpy(response->data, &state, sizeof(oaos_permission_state_t));
                    }
                }
            }
            break;
        }
        
        case PRIVACY_MSG_REQUEST_PERMISSION: {
            if (msg->data_size >= sizeof(oaos_permission_request_t)) {
                oaos_permission_request_t* request = (oaos_permission_request_t*)msg->data;
                
                oaos_permission_state_t state;
                result = oaos_privacy_request_permission(request, &state);
                
                if (result == OAOS_SUCCESS) {
                    response_size += sizeof(oaos_permission_state_t);
                    response = malloc(response_size);
                    if (response) {
                        response->result = result;
                        response->data_size = sizeof(oaos_permission_state_t);
                        memcpy(response->data, &state, sizeof(oaos_permission_state_t));
                    }
                }
            }
            break;
        }
        
        case PRIVACY_MSG_GRANT_PERMISSION: {
            if (msg->data_size >= sizeof(oaos_app_id_t) + sizeof(oaos_permission_type_t) + sizeof(oaos_permission_state_t)) {
                oaos_app_id_t* app_id = (oaos_app_id_t*)msg->data;
                oaos_permission_type_t* permission = (oaos_permission_type_t*)(msg->data + sizeof(oaos_app_id_t));
                oaos_permission_state_t* state = (oaos_permission_state_t*)(msg->data + sizeof(oaos_app_id_t) + sizeof(oaos_permission_type_t));
                
                result = oaos_privacy_grant_permission(app_id, *permission, *state);
            }
            break;
        }
        
        case PRIVACY_MSG_LOG_ACCESS: {
            if (msg->data_size >= sizeof(oaos_data_access_event_t)) {
                oaos_data_access_event_t* event = (oaos_data_access_event_t*)msg->data;
                result = oaos_privacy_log_data_access(event);
            }
            break;
        }
        
        case PRIVACY_MSG_GET_SETTINGS: {
            oaos_privacy_settings_t settings;
            result = oaos_privacy_get_settings(&settings);
            
            if (result == OAOS_SUCCESS) {
                response_size += sizeof(oaos_privacy_settings_t);
                response = malloc(response_size);
                if (response) {
                    response->result = result;
                    response->data_size = sizeof(oaos_privacy_settings_t);
                    memcpy(response->data, &settings, sizeof(oaos_privacy_settings_t));
                }
            }
            break;
        }
        
        case PRIVACY_MSG_SET_SETTINGS: {
            if (msg->data_size >= sizeof(oaos_privacy_settings_t)) {
                oaos_privacy_settings_t* settings = (oaos_privacy_settings_t*)msg->data;
                result = oaos_privacy_set_settings(settings);
            }
            break;
        }
        
        case PRIVACY_MSG_GET_DASHBOARD: {
            oaos_privacy_dashboard_t dashboard;
            result = oaos_privacy_get_dashboard_data(&dashboard);
            
            if (result == OAOS_SUCCESS) {
                response_size += sizeof(oaos_privacy_dashboard_t);
                response = malloc(response_size);
                if (response) {
                    response->result = result;
                    response->data_size = sizeof(oaos_privacy_dashboard_t);
                    memcpy(response->data, &dashboard, sizeof(oaos_privacy_dashboard_t));
                }
            }
            break;
        }
        
        default:
            result = OAOS_ERROR_INVALID_PARAM;
            break;
    }
    
    // Send response
    if (!response) {
        response = malloc(response_size);
        if (response) {
            response->result = result;
            response->data_size = 0;
        }
    }
    
    if (response) {
        send(client_socket, response, response_size, 0);
        free(response);
    }
}

static void* server_thread_func(void* arg)
{
    struct sockaddr_un client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    oaos_log(OAOS_LOG_INFO, "PRIVACY_MGR", "Privacy Manager server thread started");
    
    while (g_service_state.running) {
        int client_socket = accept(g_service_state.server_socket, 
                                  (struct sockaddr*)&client_addr, &client_len);
        
        if (client_socket < 0) {
            if (g_service_state.running) {
                oaos_log(OAOS_LOG_ERROR, "PRIVACY_MGR", "Failed to accept client connection");
            }
            continue;
        }
        
        // Add client to list
        pthread_mutex_lock(&g_service_state.clients_mutex);
        if (g_service_state.client_count < MAX_CLIENTS) {
            g_service_state.client_sockets[g_service_state.client_count++] = client_socket;
        }
        pthread_mutex_unlock(&g_service_state.clients_mutex);
        
        // Handle client messages
        char buffer[4096];
        ssize_t bytes_received;
        
        while ((bytes_received = recv(client_socket, buffer, sizeof(buffer), 0)) > 0) {
            if (bytes_received >= sizeof(privacy_ipc_message_t)) {
                privacy_ipc_message_t* msg = (privacy_ipc_message_t*)buffer;
                
                // Validate message
                if (bytes_received >= sizeof(privacy_ipc_message_t) + msg->data_size) {
                    handle_client_message(client_socket, msg);
                }
            }
        }
        
        // Remove client from list
        pthread_mutex_lock(&g_service_state.clients_mutex);
        for (size_t i = 0; i < g_service_state.client_count; i++) {
            if (g_service_state.client_sockets[i] == client_socket) {
                // Shift remaining clients
                memmove(&g_service_state.client_sockets[i],
                       &g_service_state.client_sockets[i + 1],
                       (g_service_state.client_count - i - 1) * sizeof(int));
                g_service_state.client_count--;
                break;
            }
        }
        pthread_mutex_unlock(&g_service_state.clients_mutex);
        
        close(client_socket);
    }
    
    oaos_log(OAOS_LOG_INFO, "PRIVACY_MGR", "Privacy Manager server thread stopped");
    return NULL;
}

static void signal_handler(int sig)
{
    if (sig == SIGTERM || sig == SIGINT) {
        oaos_log(OAOS_LOG_INFO, "PRIVACY_MGR", "Received shutdown signal");
        g_service_state.running = false;
    }
}

static oaos_result_t start_server(void)
{
    // Create Unix domain socket
    g_service_state.server_socket = socket(AF_UNIX, SOCK_STREAM, 0);
    if (g_service_state.server_socket < 0) {
        oaos_log(OAOS_LOG_ERROR, "PRIVACY_MGR", "Failed to create server socket");
        return OAOS_ERROR_IO;
    }
    
    // Remove existing socket file
    unlink(PRIVACY_SOCKET_PATH);
    
    // Bind socket
    struct sockaddr_un server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, PRIVACY_SOCKET_PATH, sizeof(server_addr.sun_path) - 1);
    
    if (bind(g_service_state.server_socket, (struct sockaddr*)&server_addr, 
             sizeof(server_addr)) < 0) {
        oaos_log(OAOS_LOG_ERROR, "PRIVACY_MGR", "Failed to bind server socket");
        close(g_service_state.server_socket);
        return OAOS_ERROR_IO;
    }
    
    // Listen for connections
    if (listen(g_service_state.server_socket, 10) < 0) {
        oaos_log(OAOS_LOG_ERROR, "PRIVACY_MGR", "Failed to listen on server socket");
        close(g_service_state.server_socket);
        unlink(PRIVACY_SOCKET_PATH);
        return OAOS_ERROR_IO;
    }
    
    // Start server thread
    if (pthread_create(&g_service_state.server_thread, NULL, server_thread_func, NULL) != 0) {
        oaos_log(OAOS_LOG_ERROR, "PRIVACY_MGR", "Failed to create server thread");
        close(g_service_state.server_socket);
        unlink(PRIVACY_SOCKET_PATH);
        return OAOS_ERROR_NO_MEMORY;
    }
    
    return OAOS_SUCCESS;
}

static void stop_server(void)
{
    if (g_service_state.running) {
        g_service_state.running = false;
        
        // Close server socket to wake up accept()
        close(g_service_state.server_socket);
        
        // Wait for server thread to finish
        pthread_join(g_service_state.server_thread, NULL);
        
        // Close all client sockets
        pthread_mutex_lock(&g_service_state.clients_mutex);
        for (size_t i = 0; i < g_service_state.client_count; i++) {
            close(g_service_state.client_sockets[i]);
        }
        g_service_state.client_count = 0;
        pthread_mutex_unlock(&g_service_state.clients_mutex);
        
        // Remove socket file
        unlink(PRIVACY_SOCKET_PATH);
    }
}

int main(int argc, char* argv[])
{
    oaos_log(OAOS_LOG_INFO, "PRIVACY_MGR", "Privacy Manager service starting");
    
    // Set up signal handlers
    signal(SIGTERM, signal_handler);
    signal(SIGINT, signal_handler);
    signal(SIGPIPE, SIG_IGN); // Ignore broken pipe
    
    // Initialize privacy system
    oaos_result_t result = oaos_privacy_init();
    if (result != OAOS_SUCCESS) {
        oaos_log(OAOS_LOG_ERROR, "PRIVACY_MGR", "Failed to initialize privacy system");
        return 1;
    }
    
    // Initialize client mutex
    if (pthread_mutex_init(&g_service_state.clients_mutex, NULL) != 0) {
        oaos_log(OAOS_LOG_ERROR, "PRIVACY_MGR", "Failed to initialize client mutex");
        oaos_privacy_cleanup();
        return 1;
    }
    
    // Start server
    g_service_state.running = true;
    result = start_server();
    if (result != OAOS_SUCCESS) {
        oaos_log(OAOS_LOG_ERROR, "PRIVACY_MGR", "Failed to start server");
        pthread_mutex_destroy(&g_service_state.clients_mutex);
        oaos_privacy_cleanup();
        return 1;
    }
    
    oaos_log(OAOS_LOG_INFO, "PRIVACY_MGR", "Privacy Manager service ready");
    
    // Main service loop
    while (g_service_state.running) {
        sleep(1);
        
        // TODO: Perform periodic maintenance tasks
        // - Clean up expired permissions
        // - Rotate access logs
        // - Generate privacy reports
    }
    
    // Cleanup
    stop_server();
    pthread_mutex_destroy(&g_service_state.clients_mutex);
    oaos_privacy_cleanup();
    
    oaos_log(OAOS_LOG_INFO, "PRIVACY_MGR", "Privacy Manager service stopped");
    return 0;
}