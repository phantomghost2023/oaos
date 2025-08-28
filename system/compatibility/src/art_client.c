/*
 * Open Android OS - ART Integration Client Library
 * 
 * Client library for communicating with the ART Integration service
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <errno.h>

#include "oaos/art_integration.h"

#define ART_INTEGRATION_SOCKET "/var/run/oaos/art_integration.sock"

static int art_fd = -1;
static uint32_t request_counter = 0;

int oaos_art_init(void) {
    struct sockaddr_un server_addr;
    
    if (art_fd != -1) {
        return 0;  // Already initialized
    }
    
    // Create socket
    art_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (art_fd == -1) {
        return -1;
    }
    
    // Connect to ART integration service
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, ART_INTEGRATION_SOCKET, 
            sizeof(server_addr.sun_path) - 1);
    
    if (connect(art_fd, (struct sockaddr*)&server_addr, 
                sizeof(server_addr)) == -1) {
        close(art_fd);
        art_fd = -1;
        return -1;
    }
    
    return 0;
}

void oaos_art_cleanup(void) {
    if (art_fd != -1) {
        close(art_fd);
        art_fd = -1;
    }
}

int oaos_art_install_apk(const char* apk_path, 
                        const char* package_name,
                        oaos_install_type_t install_type) {
    if (!apk_path || art_fd == -1) {
        return -1;
    }
    
    oaos_art_request_t request;
    oaos_art_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_ART_INSTALL_APK;
    strncpy(request.data.install.apk_path, apk_path,
            sizeof(request.data.install.apk_path) - 1);
    if (package_name) {
        strncpy(request.data.install.package_name, package_name,
                sizeof(request.data.install.package_name) - 1);
    }
    request.data.install.install_type = install_type;
    request.data.install.replace_existing = 1;
    
    // Send request
    if (send(art_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(art_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    return response.result;
}

int oaos_art_uninstall_apk(const char* package_name, uint32_t keep_data) {
    if (!package_name || art_fd == -1) {
        return -1;
    }
    
    oaos_art_request_t request;
    oaos_art_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_ART_UNINSTALL_APK;
    strncpy(request.data.uninstall.package_name, package_name,
            sizeof(request.data.uninstall.package_name) - 1);
    request.data.uninstall.keep_data = keep_data;
    
    // Send request
    if (send(art_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(art_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    return response.result;
}

int oaos_art_launch_app(const char* package_name, 
                       const char* activity_name,
                       pid_t* pid) {
    if (!package_name || !activity_name || art_fd == -1) {
        return -1;
    }
    
    oaos_art_request_t request;
    oaos_art_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_ART_LAUNCH_APP;
    strncpy(request.data.launch.package_name, package_name,
            sizeof(request.data.launch.package_name) - 1);
    strncpy(request.data.launch.activity_name, activity_name,
            sizeof(request.data.launch.activity_name) - 1);
    strcpy(request.data.launch.intent_action, "android.intent.action.MAIN");
    
    // Send request
    if (send(art_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(art_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    if (response.result == 0 && pid) {
        *pid = response.data.launch.pid;
    }
    
    return response.result;
}

int oaos_art_stop_app(const char* package_name, uint32_t force_stop) {
    if (!package_name || art_fd == -1) {
        return -1;
    }
    
    oaos_art_request_t request;
    oaos_art_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_ART_STOP_APP;
    strncpy(request.data.stop.package_name, package_name,
            sizeof(request.data.stop.package_name) - 1);
    request.data.stop.force_stop = force_stop;
    
    // Send request
    if (send(art_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(art_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    return response.result;
}

int oaos_art_list_packages(oaos_apk_package_t* packages, uint32_t max_packages) {
    if (!packages || max_packages == 0 || art_fd == -1) {
        return -1;
    }
    
    oaos_art_request_t request;
    oaos_art_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_ART_LIST_PACKAGES;
    
    // Send request
    if (send(art_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(art_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    if (response.result == 0) {
        uint32_t count = response.data.packages.count;
        if (count > max_packages) count = max_packages;
        
        memcpy(packages, response.data.packages.packages,
               count * sizeof(oaos_apk_package_t));
        return count;
    }
    
    return response.result;
}

int oaos_art_list_processes(oaos_android_process_t* processes, uint32_t max_processes) {
    if (!processes || max_processes == 0 || art_fd == -1) {
        return -1;
    }
    
    oaos_art_request_t request;
    oaos_art_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_ART_LIST_PROCESSES;
    
    // Send request
    if (send(art_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(art_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    if (response.result == 0) {
        uint32_t count = response.data.processes.count;
        if (count > max_processes) count = max_processes;
        
        memcpy(processes, response.data.processes.processes,
               count * sizeof(oaos_android_process_t));
        return count;
    }
    
    return response.result;
}

int oaos_art_get_status(oaos_art_context_t* status) {
    if (!status || art_fd == -1) {
        return -1;
    }
    
    oaos_art_request_t request;
    oaos_art_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_ART_GET_STATUS;
    
    // Send request
    if (send(art_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(art_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    if (response.result == 0) {
        *status = response.data.status;
    }
    
    return response.result;
}

int oaos_art_optimize_app(const char* package_name, uint32_t full_optimization) {
    if (!package_name || art_fd == -1) {
        return -1;
    }
    
    oaos_art_request_t request;
    oaos_art_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_ART_OPTIMIZE_APP;
    strncpy(request.data.optimize.package_name, package_name,
            sizeof(request.data.optimize.package_name) - 1);
    request.data.optimize.full_optimization = full_optimization;
    
    // Send request
    if (send(art_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(art_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    return response.result;
}

int oaos_art_clear_data(const char* package_name, 
                       uint32_t clear_cache, 
                       uint32_t clear_user_data) {
    if (!package_name || art_fd == -1) {
        return -1;
    }
    
    oaos_art_request_t request;
    oaos_art_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_ART_CLEAR_DATA;
    strncpy(request.data.clear_data.package_name, package_name,
            sizeof(request.data.clear_data.package_name) - 1);
    request.data.clear_data.clear_cache = clear_cache;
    request.data.clear_data.clear_user_data = clear_user_data;
    
    // Send request
    if (send(art_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(art_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    return response.result;
}

// Utility functions

int oaos_art_parse_apk(const char* apk_path, oaos_apk_package_t* package) {
    if (!apk_path || !package) {
        return -1;
    }
    
    // In a real implementation, this would:
    // 1. Open APK as ZIP file
    // 2. Extract AndroidManifest.xml
    // 3. Parse manifest using AAPT or similar
    // 4. Extract package name, version, permissions
    // 5. Identify native libraries and architectures
    
    // For demonstration, return mock data
    memset(package, 0, sizeof(oaos_apk_package_t));
    strcpy(package->package_name, "com.example.app");
    strcpy(package->version_name, "1.0.0");
    package->version_code = 1;
    strncpy(package->apk_path, apk_path, sizeof(package->apk_path) - 1);
    package->install_type = OAOS_INSTALL_TYPE_USER;
    package->is_enabled = 1;
    
    return 0;
}

int oaos_art_verify_apk(const char* apk_path) {
    if (!apk_path) {
        return -1;
    }
    
    // In a real implementation, this would:
    // 1. Verify APK signature using jarsigner
    // 2. Check certificate chain
    // 3. Validate against trusted certificates
    // 4. Check for known malicious signatures
    
    // For demonstration, always return success
    return 0;
}

int oaos_art_get_default_sandbox_profile(oaos_install_type_t install_type,
                                        oaos_sandbox_profile_t* profile) {
    if (!profile) {
        return -1;
    }
    
    memset(profile, 0, sizeof(oaos_sandbox_profile_t));
    
    switch (install_type) {
        case OAOS_INSTALL_TYPE_USER:
            // User applications get restricted access
            profile->network_access = 1;
            profile->filesystem_access = 0;  // Limited to app directories
            profile->device_access = 0;      // Requires explicit permissions
            profile->ipc_access = 1;         // Limited IPC
            profile->memory_limit_mb = 512;
            profile->cpu_limit_percent = 25;
            profile->network_quota_mb = 100;
            profile->storage_quota_mb = 1024;
            break;
            
        case OAOS_INSTALL_TYPE_SYSTEM:
            // System applications get more privileges
            profile->network_access = 1;
            profile->filesystem_access = 1;
            profile->device_access = 1;
            profile->ipc_access = 1;
            profile->memory_limit_mb = 1024;
            profile->cpu_limit_percent = 50;
            profile->network_quota_mb = 500;
            profile->storage_quota_mb = 5120;
            break;
            
        case OAOS_INSTALL_TYPE_PRIVILEGED:
            // Privileged applications get maximum privileges
            profile->network_access = 1;
            profile->filesystem_access = 1;
            profile->device_access = 1;
            profile->ipc_access = 1;
            profile->memory_limit_mb = 2048;
            profile->cpu_limit_percent = 75;
            profile->network_quota_mb = 1000;
            profile->storage_quota_mb = 10240;
            break;
    }
    
    return 0;
}

int oaos_art_is_package_installed(const char* package_name) {
    if (!package_name) {
        return -1;
    }
    
    oaos_apk_package_t packages[50];
    int count = oaos_art_list_packages(packages, 50);
    
    if (count < 0) {
        return -1;
    }
    
    for (int i = 0; i < count; i++) {
        if (strcmp(packages[i].package_name, package_name) == 0) {
            return 1;  // Found
        }
    }
    
    return 0;  // Not found
}

int oaos_art_get_package_info(const char* package_name, oaos_apk_package_t* package) {
    if (!package_name || !package) {
        return -1;
    }
    
    oaos_apk_package_t packages[50];
    int count = oaos_art_list_packages(packages, 50);
    
    if (count < 0) {
        return -1;
    }
    
    for (int i = 0; i < count; i++) {
        if (strcmp(packages[i].package_name, package_name) == 0) {
            *package = packages[i];
            return 0;  // Found
        }
    }
    
    return -1;  // Not found
}

const char* oaos_app_state_to_string(oaos_app_state_t state) {
    switch (state) {
        case OAOS_APP_STATE_INSTALLED: return "Installed";
        case OAOS_APP_STATE_RUNNING: return "Running";
        case OAOS_APP_STATE_PAUSED: return "Paused";
        case OAOS_APP_STATE_STOPPED: return "Stopped";
        case OAOS_APP_STATE_CRASHED: return "Crashed";
        default: return "Unknown";
    }
}

const char* oaos_install_type_to_string(oaos_install_type_t type) {
    switch (type) {
        case OAOS_INSTALL_TYPE_USER: return "User";
        case OAOS_INSTALL_TYPE_SYSTEM: return "System";
        case OAOS_INSTALL_TYPE_PRIVILEGED: return "Privileged";
        default: return "Unknown";
    }
}

const char* oaos_art_format_memory(uint64_t kb_size, char* buffer, size_t buffer_size) {
    if (!buffer || buffer_size == 0) {
        return "Invalid";
    }
    
    if (kb_size < 1024) {
        snprintf(buffer, buffer_size, "%lu KB", kb_size);
    } else if (kb_size < 1024 * 1024) {
        snprintf(buffer, buffer_size, "%.1f MB", kb_size / 1024.0);
    } else {
        snprintf(buffer, buffer_size, "%.1f GB", kb_size / (1024.0 * 1024.0));
    }
    
    return buffer;
}

const char* oaos_art_get_api_level(void) {
    // Return Android API level supported by this ART integration
    return "34";  // Android 14
}

int oaos_art_is_ready(void) {
    oaos_art_context_t status;
    if (oaos_art_get_status(&status) == 0) {
        return status.art_loaded;
    }
    return 0;
}

int oaos_art_trigger_gc(void) {
    // In a real implementation, this would trigger garbage collection
    // for all running Android processes
    return 0;
}

int oaos_art_get_statistics(uint32_t* total_packages, 
                           uint32_t* running_processes,
                           uint64_t* memory_usage_kb) {
    oaos_art_context_t status;
    if (oaos_art_get_status(&status) != 0) {
        return -1;
    }
    
    if (total_packages) {
        *total_packages = status.packages_installed;
    }
    
    if (running_processes) {
        *running_processes = status.processes_running;
    }
    
    if (memory_usage_kb) {
        *memory_usage_kb = status.total_memory_usage_kb;
    }
    
    return 0;
}