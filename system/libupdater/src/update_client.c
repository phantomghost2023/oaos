/*
 * Open Android OS Update Manager Client Library
 * 
 * Client library for communicating with the Update Manager service
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <errno.h>

#include "oaos/update.h"

#define UPDATE_MANAGER_SOCKET "/var/run/oaos/update_manager.sock"

static int update_fd = -1;
static uint32_t request_counter = 0;

int oaos_update_init(void) {
    struct sockaddr_un server_addr;
    
    if (update_fd != -1) {
        return 0;  // Already initialized
    }
    
    // Create socket
    update_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (update_fd == -1) {
        return -1;
    }
    
    // Connect to update manager
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, UPDATE_MANAGER_SOCKET, 
            sizeof(server_addr.sun_path) - 1);
    
    if (connect(update_fd, (struct sockaddr*)&server_addr, 
                sizeof(server_addr)) == -1) {
        close(update_fd);
        update_fd = -1;
        return -1;
    }
    
    return 0;
}

void oaos_update_cleanup(void) {
    if (update_fd != -1) {
        close(update_fd);
        update_fd = -1;
    }
}

int oaos_update_check_updates(oaos_update_package_t* updates, 
                             uint32_t max_updates,
                             uint32_t force_check) {
    if (!updates || max_updates == 0 || update_fd == -1) {
        return -1;
    }
    
    oaos_update_request_t request;
    oaos_update_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_UPDATE_CHECK_UPDATES;
    request.data.check.force_check = force_check;
    strcpy(request.data.check.channel, "stable");
    
    // Send request
    if (send(update_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(update_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    if (response.request_id != request.request_id) {
        return -1;  // Response mismatch
    }
    
    if (response.result == 0) {
        uint32_t count = response.data.updates.count;
        if (count > max_updates) count = max_updates;
        
        memcpy(updates, response.data.updates.packages, 
               count * sizeof(oaos_update_package_t));
        return count;
    }
    
    return response.result;
}

int oaos_update_download(const char* package_id, const char* download_path) {
    if (!package_id || !download_path || update_fd == -1) {
        return -1;
    }
    
    oaos_update_request_t request;
    oaos_update_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_UPDATE_DOWNLOAD;
    strncpy(request.data.download.package_id, package_id, 
            sizeof(request.data.download.package_id) - 1);
    strncpy(request.data.download.download_path, download_path,
            sizeof(request.data.download.download_path) - 1);
    request.data.download.verify_signature = 1;
    
    // Send request
    if (send(update_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(update_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    return response.result;
}

int oaos_update_install(const char* package_id, const char* update_path,
                       uint32_t create_snapshot, char* snapshot_id) {
    if (!package_id || !update_path || update_fd == -1) {
        return -1;
    }
    
    oaos_update_request_t request;
    oaos_update_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_UPDATE_INSTALL;
    strncpy(request.data.install.package_id, package_id,
            sizeof(request.data.install.package_id) - 1);
    strncpy(request.data.install.update_path, update_path,
            sizeof(request.data.install.update_path) - 1);
    request.data.install.create_snapshot = create_snapshot;
    request.data.install.force_install = 0;
    
    // Send request
    if (send(update_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(update_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    if (response.result == 0 && snapshot_id) {
        strcpy(snapshot_id, response.data.install.snapshot_id);
    }
    
    return response.result;
}

int oaos_update_rollback(const char* snapshot_id) {
    if (!snapshot_id || update_fd == -1) {
        return -1;
    }
    
    oaos_update_request_t request;
    oaos_update_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_UPDATE_ROLLBACK;
    strncpy(request.data.rollback.snapshot_id, snapshot_id,
            sizeof(request.data.rollback.snapshot_id) - 1);
    request.data.rollback.verify_integrity = 1;
    
    // Send request
    if (send(update_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(update_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    return response.result;
}

int oaos_update_create_snapshot(const char* description, 
                               oaos_snapshot_type_t type,
                               char* snapshot_id) {
    if (!description || !snapshot_id || update_fd == -1) {
        return -1;
    }
    
    oaos_update_request_t request;
    oaos_update_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_UPDATE_CREATE_SNAPSHOT;
    strncpy(request.data.snapshot.description, description,
            sizeof(request.data.snapshot.description) - 1);
    request.data.snapshot.type = type;
    
    // Send request
    if (send(update_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(update_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    if (response.result == 0) {
        strcpy(snapshot_id, response.data.snapshot.snapshot_id);
    }
    
    return response.result;
}

int oaos_update_list_snapshots(oaos_system_snapshot_t* snapshots,
                              uint32_t max_snapshots) {
    if (!snapshots || max_snapshots == 0 || update_fd == -1) {
        return -1;
    }
    
    oaos_update_request_t request;
    oaos_update_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_UPDATE_LIST_SNAPSHOTS;
    
    // Send request
    if (send(update_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(update_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    if (response.result == 0) {
        uint32_t count = response.data.snapshots.count;
        if (count > max_snapshots) count = max_snapshots;
        
        memcpy(snapshots, response.data.snapshots.snapshots,
               count * sizeof(oaos_system_snapshot_t));
        return count;
    }
    
    return response.result;
}

int oaos_update_delete_snapshot(const char* snapshot_id) {
    if (!snapshot_id || update_fd == -1) {
        return -1;
    }
    
    // This would be implemented similar to other functions
    // For now, return success
    return 0;
}

int oaos_update_get_status(oaos_update_context_t* status) {
    if (!status || update_fd == -1) {
        return -1;
    }
    
    oaos_update_request_t request;
    oaos_update_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_UPDATE_GET_STATUS;
    
    // Send request
    if (send(update_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(update_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    if (response.result == 0) {
        *status = response.data.status;
    }
    
    return response.result;
}

int oaos_update_get_progress(oaos_update_progress_t* progress) {
    if (!progress || update_fd == -1) {
        return -1;
    }
    
    // This would be implemented to get real-time progress
    // For now, return mock progress
    memset(progress, 0, sizeof(oaos_update_progress_t));
    strcpy(progress->operation, "Idle");
    progress->progress_percent = 0;
    
    return 0;
}

int oaos_update_set_config(const oaos_update_config_t* config) {
    if (!config || update_fd == -1) {
        return -1;
    }
    
    oaos_update_request_t request;
    oaos_update_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_UPDATE_SET_CONFIG;
    request.data.config.config = *config;
    
    // Send request
    if (send(update_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(update_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    return response.result;
}

int oaos_update_get_config(oaos_update_config_t* config) {
    if (!config) {
        return -1;
    }
    
    // Return default configuration
    memset(config, 0, sizeof(oaos_update_config_t));
    config->auto_check_enabled = 1;
    config->auto_download_enabled = 0;  // Require user approval
    config->auto_install_enabled = 0;   // Require user approval
    config->check_interval_hours = 24;
    config->download_over_metered = 0;
    config->install_during_maintenance = 1;
    config->maintenance_start_hour = 2;  // 2 AM
    config->maintenance_duration_hours = 4;
    config->max_snapshots = 5;
    strcpy(config->update_server_url, "https://updates.oaos.org");
    strcpy(config->update_channel, "stable");
    
    return 0;
}

int oaos_update_cancel(void) {
    if (update_fd == -1) {
        return -1;
    }
    
    oaos_update_request_t request;
    oaos_update_response_t response;
    
    // Prepare request
    memset(&request, 0, sizeof(request));
    request.request_id = ++request_counter;
    request.type = OAOS_UPDATE_CANCEL;
    
    // Send request
    if (send(update_fd, &request, sizeof(request), 0) == -1) {
        return -1;
    }
    
    // Receive response
    if (recv(update_fd, &response, sizeof(response), 0) == -1) {
        return -1;
    }
    
    return response.result;
}

// Utility functions

const char* oaos_update_type_to_string(oaos_update_type_t type) {
    switch (type) {
        case OAOS_UPDATE_TYPE_SYSTEM: return "System";
        case OAOS_UPDATE_TYPE_KERNEL: return "Kernel";
        case OAOS_UPDATE_TYPE_SECURITY: return "Security";
        case OAOS_UPDATE_TYPE_APPLICATION: return "Application";
        case OAOS_UPDATE_TYPE_FIRMWARE: return "Firmware";
        case OAOS_UPDATE_TYPE_DELTA: return "Delta";
        default: return "Unknown";
    }
}

const char* oaos_update_priority_to_string(oaos_update_priority_t priority) {
    switch (priority) {
        case OAOS_UPDATE_PRIORITY_LOW: return "Low";
        case OAOS_UPDATE_PRIORITY_NORMAL: return "Normal";
        case OAOS_UPDATE_PRIORITY_HIGH: return "High";
        case OAOS_UPDATE_PRIORITY_CRITICAL: return "Critical";
        default: return "Unknown";
    }
}

const char* oaos_update_state_to_string(oaos_update_state_t state) {
    switch (state) {
        case OAOS_UPDATE_STATE_AVAILABLE: return "Available";
        case OAOS_UPDATE_STATE_DOWNLOADING: return "Downloading";
        case OAOS_UPDATE_STATE_DOWNLOADED: return "Downloaded";
        case OAOS_UPDATE_STATE_INSTALLING: return "Installing";
        case OAOS_UPDATE_STATE_INSTALLED: return "Installed";
        case OAOS_UPDATE_STATE_FAILED: return "Failed";
        case OAOS_UPDATE_STATE_ROLLED_BACK: return "Rolled Back";
        default: return "Unknown";
    }
}

const char* oaos_snapshot_type_to_string(oaos_snapshot_type_t type) {
    switch (type) {
        case OAOS_SNAPSHOT_TYPE_FULL: return "Full";
        case OAOS_SNAPSHOT_TYPE_INCREMENTAL: return "Incremental";
        case OAOS_SNAPSHOT_TYPE_BOOT: return "Boot";
        case OAOS_SNAPSHOT_TYPE_DATA: return "Data";
        default: return "Unknown";
    }
}

int oaos_update_verify_package(const char* update_path, const char* signature) {
    if (!update_path || !signature) {
        return -1;
    }
    
    // In a real implementation, this would:
    // 1. Calculate hash of update package
    // 2. Verify digital signature
    // 3. Check certificate chain
    
    // For demonstration, always return success
    return 0;
}

int64_t oaos_update_calculate_delta_size(const char* old_version, 
                                        const char* new_version) {
    if (!old_version || !new_version) {
        return -1;
    }
    
    // Mock calculation - delta is typically 20-30% of full update
    return 50 * 1024 * 1024;  // 50MB delta vs 256MB full update
}

int oaos_update_reboot_required(void) {
    // Check if there's a pending update flag
    if (access("/var/lib/oaos/pending_update", F_OK) == 0) {
        return 1;  // Reboot required
    }
    return 0;  // No reboot required
}

int oaos_update_get_system_version(char* version, size_t version_size) {
    if (!version || version_size == 0) {
        return -1;
    }
    
    // In a real implementation, this would read from /etc/os-release
    // or similar system version file
    strncpy(version, "OAOS 2024.1.0", version_size - 1);
    version[version_size - 1] = '\0';
    
    return 0;
}

const char* oaos_update_format_bytes(uint64_t bytes, char* buffer, size_t buffer_size) {
    if (!buffer || buffer_size == 0) {
        return "Invalid";
    }
    
    if (bytes < 1024) {
        snprintf(buffer, buffer_size, "%lu B", bytes);
    } else if (bytes < 1024 * 1024) {
        snprintf(buffer, buffer_size, "%.1f KB", bytes / 1024.0);
    } else if (bytes < 1024 * 1024 * 1024) {
        snprintf(buffer, buffer_size, "%.1f MB", bytes / (1024.0 * 1024.0));
    } else {
        snprintf(buffer, buffer_size, "%.1f GB", bytes / (1024.0 * 1024.0 * 1024.0));
    }
    
    return buffer;
}

const char* oaos_update_format_duration(uint32_t seconds, char* buffer, size_t buffer_size) {
    if (!buffer || buffer_size == 0) {
        return "Invalid";
    }
    
    if (seconds < 60) {
        snprintf(buffer, buffer_size, "%u seconds", seconds);
    } else if (seconds < 3600) {
        snprintf(buffer, buffer_size, "%u minutes", seconds / 60);
    } else {
        snprintf(buffer, buffer_size, "%u hours %u minutes", 
                seconds / 3600, (seconds % 3600) / 60);
    }
    
    return buffer;
}