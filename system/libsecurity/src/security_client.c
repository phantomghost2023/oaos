/*
 * Open Android OS Security Manager Client Library
 * 
 * Client library for communicating with the Security Manager service
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <errno.h>
#include <openssl/sha.h>

#include "oaos/security.h"

#define SECURITY_MANAGER_SOCKET "/var/run/oaos/security_manager.sock"

static int security_fd = -1;
static uint32_t request_counter = 0;

int oaos_security_init(void) {
    struct sockaddr_un server_addr;
    
    if (security_fd != -1) {
        return 0;  // Already initialized
    }
    
    // Create socket
    security_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (security_fd == -1) {
        return -1;
    }
    
    // Connect to security manager
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, SECURITY_MANAGER_SOCKET, 
            sizeof(server_addr.sun_path) - 1);
    
    if (connect(security_fd, (struct sockaddr*)&server_addr, 
                sizeof(server_addr)) == -1) {
        close(security_fd);
        security_fd = -1;
        return -1;
    }
    
    return 0;
}

void oaos_security_cleanup(void) {
    if (security_fd != -1) {
        close(security_fd);
        security_fd = -1;
    }
}

int oaos_security_scan_app(const char* app_path, oaos_scan_result_t* result) {
    if (!app_path || !result || security_fd == -1) {
        return -1;
    }
    
    oaos_security_request_t request;
    oaos_security_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_SECURITY_SCAN_APP;
    strncpy(request.data.scan.app_path, app_path, 
            sizeof(request.data.scan.app_path) - 1);
    request.data.scan.deep_scan = 1;
    
    // Send request
    if (send(security_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(security_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    if (response.request_id != request.request_id) {
        return -1;  // Response mismatch
    }
    
    if (response.result == 0) {
        *result = response.data.scan_result;
    }
    
    return response.result;
}

int oaos_security_create_sandbox(const char* app_id, 
                                const oaos_sandbox_profile_t* profile) {
    if (!app_id || !profile || security_fd == -1) {
        return -1;
    }
    
    oaos_security_request_t request;
    oaos_security_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_SECURITY_CREATE_SANDBOX;
    strncpy(request.data.sandbox.app_id, app_id, 
            sizeof(request.data.sandbox.app_id) - 1);
    request.data.sandbox.profile = *profile;
    
    // Send request
    if (send(security_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(security_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    return response.result;
}

int oaos_security_destroy_sandbox(const char* app_id) {
    if (!app_id || security_fd == -1) {
        return -1;
    }
    
    oaos_security_request_t request;
    oaos_security_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_SECURITY_DESTROY_SANDBOX;
    strncpy(request.data.sandbox.app_id, app_id, 
            sizeof(request.data.sandbox.app_id) - 1);
    
    // Send request
    if (send(security_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(security_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    return response.result;
}

int oaos_security_verify_integrity(void) {
    if (security_fd == -1) {
        return -1;
    }
    
    oaos_security_request_t request;
    oaos_security_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_SECURITY_VERIFY_INTEGRITY;
    
    // Send request
    if (send(security_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(security_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    return response.result;
}

int oaos_security_setup_vpn(const oaos_vpn_config_t* config) {
    if (!config || security_fd == -1) {
        return -1;
    }
    
    oaos_security_request_t request;
    oaos_security_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_SECURITY_SETUP_VPN;
    request.data.vpn.config = *config;
    
    // Send request
    if (send(security_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(security_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    return response.result;
}

int oaos_security_get_events(oaos_security_event_t* events, 
                            uint32_t max_events,
                            oaos_security_level_t min_severity) {
    if (!events || max_events == 0 || security_fd == -1) {
        return -1;
    }
    
    oaos_security_request_t request;
    oaos_security_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_SECURITY_GET_EVENTS;
    request.data.events.max_events = max_events;
    request.data.events.min_severity = min_severity;
    
    // Send request
    if (send(security_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(security_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    if (response.result == 0) {
        uint32_t count = response.data.events.count;
        if (count > max_events) count = max_events;
        
        memcpy(events, response.data.events.events, 
               count * sizeof(oaos_security_event_t));
        return count;
    }
    
    return response.result;
}

int oaos_security_get_status(oaos_security_context_t* status) {
    if (!status || security_fd == -1) {
        return -1;
    }
    
    oaos_security_request_t request;
    oaos_security_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_SECURITY_GET_STATUS;
    
    // Send request
    if (send(security_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(security_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    if (response.result == 0) {
        *status = response.data.status;
    }
    
    return response.result;
}

int oaos_security_update_signatures(const char* db_path) {
    if (!db_path || security_fd == -1) {
        return -1;
    }
    
    // This would implement signature database update
    // For now, return success
    return 0;
}

// Utility functions

int calculate_file_hash(const char* file_path, char* hash_output) {
    if (!file_path || !hash_output) {
        return -1;
    }
    
    FILE *file = fopen(file_path, "rb");
    if (!file) {
        return -1;
    }
    
    SHA256_CTX sha256;
    SHA256_Init(&sha256);
    
    char buffer[8192];
    size_t bytes_read;
    
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        SHA256_Update(&sha256, buffer, bytes_read);
    }
    
    fclose(file);
    
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_Final(hash, &sha256);
    
    // Convert to hex string
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        sprintf(hash_output + (i * 2), "%02x", hash[i]);
    }
    hash_output[64] = '\0';
    
    return 0;
}

int oaos_security_selinux_status(void) {
    FILE *status_file = fopen("/sys/fs/selinux/enforce", "r");
    if (!status_file) {
        return 0;  // SELinux not available
    }
    
    char status;
    if (fread(&status, 1, 1, status_file) == 1) {
        fclose(status_file);
        return (status == '1') ? 1 : 0;
    }
    
    fclose(status_file);
    return 0;
}

int oaos_security_get_default_profile(const char* app_type, 
                                     oaos_sandbox_profile_t* profile) {
    if (!app_type || !profile) {
        return -1;
    }
    
    memset(profile, 0, sizeof(oaos_sandbox_profile_t));
    
    if (strcmp(app_type, "system") == 0) {
        // System applications get more privileges
        profile->network_access = 1;
        profile->filesystem_access = 1;
        profile->device_access = 1;
        profile->ipc_access = 1;
        profile->memory_limit_mb = 512;
        profile->cpu_limit_percent = 50;
    } else if (strcmp(app_type, "user") == 0) {
        // User applications get limited privileges
        profile->network_access = 1;
        profile->filesystem_access = 0;  // Limited to app directory
        profile->device_access = 0;      // Requires explicit permission
        profile->ipc_access = 0;         // Limited IPC
        profile->memory_limit_mb = 256;
        profile->cpu_limit_percent = 25;
    } else if (strcmp(app_type, "untrusted") == 0) {
        // Untrusted applications get minimal privileges
        profile->network_access = 0;     // No network by default
        profile->filesystem_access = 0;  // Very limited filesystem access
        profile->device_access = 0;      // No device access
        profile->ipc_access = 0;         // No IPC
        profile->memory_limit_mb = 128;
        profile->cpu_limit_percent = 10;
    } else {
        return -1;  // Unknown app type
    }
    
    return 0;
}

const char* oaos_security_level_to_string(oaos_security_level_t level) {
    switch (level) {
        case OAOS_SECURITY_LEVEL_INFO: return "INFO";
        case OAOS_SECURITY_LEVEL_WARNING: return "WARNING";
        case OAOS_SECURITY_LEVEL_ERROR: return "ERROR";
        case OAOS_SECURITY_LEVEL_CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}

const char* oaos_threat_level_to_string(oaos_threat_level_t level) {
    switch (level) {
        case OAOS_THREAT_NONE: return "NONE";
        case OAOS_THREAT_LOW: return "LOW";
        case OAOS_THREAT_MEDIUM: return "MEDIUM";
        case OAOS_THREAT_HIGH: return "HIGH";
        case OAOS_THREAT_CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}

const char* oaos_security_event_type_to_string(oaos_security_event_type_t type) {
    switch (type) {
        case OAOS_SECURITY_EVENT_SERVICE_START: return "SERVICE_START";
        case OAOS_SECURITY_EVENT_SERVICE_STOP: return "SERVICE_STOP";
        case OAOS_SECURITY_EVENT_MALWARE_DETECTED: return "MALWARE_DETECTED";
        case OAOS_SECURITY_EVENT_APP_SCANNED: return "APP_SCANNED";
        case OAOS_SECURITY_EVENT_SANDBOX_CREATED: return "SANDBOX_CREATED";
        case OAOS_SECURITY_EVENT_SANDBOX_VIOLATION: return "SANDBOX_VIOLATION";
        case OAOS_SECURITY_EVENT_INTEGRITY_CHECK: return "INTEGRITY_CHECK";
        case OAOS_SECURITY_EVENT_INTEGRITY_FAILURE: return "INTEGRITY_FAILURE";
        case OAOS_SECURITY_EVENT_VPN_CONNECTED: return "VPN_CONNECTED";
        case OAOS_SECURITY_EVENT_VPN_DISCONNECTED: return "VPN_DISCONNECTED";
        case OAOS_SECURITY_EVENT_DNS_CONFIGURED: return "DNS_CONFIGURED";
        case OAOS_SECURITY_EVENT_DB_UPDATE: return "DB_UPDATE";
        case OAOS_SECURITY_EVENT_SUSPICIOUS_ACTIVITY: return "SUSPICIOUS_ACTIVITY";
        default: return "UNKNOWN";
    }
}