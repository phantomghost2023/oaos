/*
 * Open Android OS Update Manager API
 * 
 * Provides update management services including delta updates,
 * rollback mechanisms, staged rollouts, and user approval systems.
 * 
 * Requirements: 4.1, 4.2
 */

#ifndef OAOS_UPDATE_H
#define OAOS_UPDATE_H

#include <stdint.h>
#include <time.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

// Update service constants
#define OAOS_UPDATE_API_VERSION 1
#define OAOS_MAX_PACKAGE_ID_LENGTH 64
#define OAOS_MAX_VERSION_LENGTH 32
#define OAOS_MAX_DESCRIPTION_LENGTH 256
#define OAOS_MAX_CHANGELOG_LENGTH 1024
#define OAOS_MAX_URL_LENGTH 512
#define OAOS_MAX_SIGNATURE_LENGTH 128
#define OAOS_MAX_SNAPSHOT_ID_LENGTH 64

// Update types
typedef enum {
    OAOS_UPDATE_TYPE_SYSTEM = 0,        // Full system update
    OAOS_UPDATE_TYPE_KERNEL = 1,        // Kernel update only
    OAOS_UPDATE_TYPE_SECURITY = 2,      // Security patches
    OAOS_UPDATE_TYPE_APPLICATION = 3,   // Application updates
    OAOS_UPDATE_TYPE_FIRMWARE = 4,      // Firmware updates
    OAOS_UPDATE_TYPE_DELTA = 5          // Delta/incremental update
} oaos_update_type_t;

// Update priority levels
typedef enum {
    OAOS_UPDATE_PRIORITY_LOW = 0,       // Optional updates
    OAOS_UPDATE_PRIORITY_NORMAL = 1,    // Regular updates
    OAOS_UPDATE_PRIORITY_HIGH = 2,      // Important updates
    OAOS_UPDATE_PRIORITY_CRITICAL = 3   // Critical security updates
} oaos_update_priority_t;

// Update states
typedef enum {
    OAOS_UPDATE_STATE_AVAILABLE = 0,    // Update available for download
    OAOS_UPDATE_STATE_DOWNLOADING = 1,  // Currently downloading
    OAOS_UPDATE_STATE_DOWNLOADED = 2,   // Downloaded, ready to install
    OAOS_UPDATE_STATE_INSTALLING = 3,   // Currently installing
    OAOS_UPDATE_STATE_INSTALLED = 4,    // Installed, pending reboot
    OAOS_UPDATE_STATE_FAILED = 5,       // Installation failed
    OAOS_UPDATE_STATE_ROLLED_BACK = 6   // Rolled back to previous version
} oaos_update_state_t;

// Snapshot types
typedef enum {
    OAOS_SNAPSHOT_TYPE_FULL = 0,        // Full system snapshot
    OAOS_SNAPSHOT_TYPE_INCREMENTAL = 1, // Incremental snapshot
    OAOS_SNAPSHOT_TYPE_BOOT = 2,        // Boot partition only
    OAOS_SNAPSHOT_TYPE_DATA = 3         // Data partition only
} oaos_snapshot_type_t;

// Request types for update service
typedef enum {
    OAOS_UPDATE_CHECK_UPDATES = 0,      // Check for available updates
    OAOS_UPDATE_DOWNLOAD = 1,           // Download update package
    OAOS_UPDATE_INSTALL = 2,            // Install update package
    OAOS_UPDATE_ROLLBACK = 3,           // Rollback to snapshot
    OAOS_UPDATE_CREATE_SNAPSHOT = 4,    // Create system snapshot
    OAOS_UPDATE_LIST_SNAPSHOTS = 5,     // List available snapshots
    OAOS_UPDATE_DELETE_SNAPSHOT = 6,    // Delete snapshot
    OAOS_UPDATE_GET_STATUS = 7,         // Get update manager status
    OAOS_UPDATE_SET_CONFIG = 8,         // Set update configuration
    OAOS_UPDATE_CANCEL = 9              // Cancel ongoing operation
} oaos_update_request_type_t;

// Update package information
typedef struct {
    char package_id[OAOS_MAX_PACKAGE_ID_LENGTH];
    char version[OAOS_MAX_VERSION_LENGTH];
    char description[OAOS_MAX_DESCRIPTION_LENGTH];
    char changelog[OAOS_MAX_CHANGELOG_LENGTH];
    uint64_t size_bytes;
    char download_url[OAOS_MAX_URL_LENGTH];
    char signature[OAOS_MAX_SIGNATURE_LENGTH];
    oaos_update_type_t type;
    oaos_update_priority_t priority;
    time_t release_date;
    uint32_t requires_reboot;
    uint32_t is_delta_update;
    char base_version[OAOS_MAX_VERSION_LENGTH];  // For delta updates
} oaos_update_package_t;

// System snapshot information
typedef struct {
    char snapshot_id[OAOS_MAX_SNAPSHOT_ID_LENGTH];
    char description[OAOS_MAX_DESCRIPTION_LENGTH];
    time_t created;
    uint64_t size_bytes;
    oaos_snapshot_type_t type;
    char partition_info[512];
    uint32_t is_bootable;
    uint32_t is_current;
} oaos_system_snapshot_t;

// Update progress information
typedef struct {
    char operation[64];                 // Current operation description
    uint32_t progress_percent;          // Progress percentage (0-100)
    uint64_t bytes_downloaded;          // Bytes downloaded so far
    uint64_t total_bytes;               // Total bytes to download
    uint32_t estimated_time_remaining;  // Estimated time in seconds
    char current_file[256];             // Currently processing file
} oaos_update_progress_t;

// Update configuration
typedef struct {
    uint32_t auto_check_enabled;        // Automatically check for updates
    uint32_t auto_download_enabled;     // Automatically download updates
    uint32_t auto_install_enabled;      // Automatically install updates
    uint32_t check_interval_hours;      // Check interval in hours
    uint32_t download_over_metered;     // Allow download over metered connections
    uint32_t install_during_maintenance; // Install during maintenance window
    uint32_t maintenance_start_hour;    // Maintenance window start (0-23)
    uint32_t maintenance_duration_hours; // Maintenance window duration
    uint32_t max_snapshots;             // Maximum snapshots to keep
    char update_server_url[OAOS_MAX_URL_LENGTH];
    char update_channel[32];            // "stable", "beta", "dev"
} oaos_update_config_t;

// Update manager context
typedef struct {
    uint32_t initialized;
    uint32_t auto_check_enabled;
    uint32_t auto_download_enabled;
    uint32_t auto_install_enabled;
    uint32_t rollback_enabled;
    time_t last_check_time;
    time_t last_update_time;
    uint32_t updates_available;
    uint32_t snapshots_available;
    char current_version[OAOS_MAX_VERSION_LENGTH];
    char update_channel[32];
    oaos_update_state_t current_state;
} oaos_update_context_t;

// Request/Response structures for IPC
typedef struct {
    uint32_t request_id;
    oaos_update_request_type_t type;
    union {
        struct {
            uint32_t force_check;       // Force check even if recently checked
            char channel[32];           // Update channel to check
        } check;
        
        struct {
            char package_id[OAOS_MAX_PACKAGE_ID_LENGTH];
            char download_path[512];
            uint32_t verify_signature;
        } download;
        
        struct {
            char package_id[OAOS_MAX_PACKAGE_ID_LENGTH];
            char update_path[512];
            uint32_t create_snapshot;   // Create snapshot before install
            uint32_t force_install;     // Skip compatibility checks
        } install;
        
        struct {
            char snapshot_id[OAOS_MAX_SNAPSHOT_ID_LENGTH];
            uint32_t verify_integrity;
        } rollback;
        
        struct {
            char description[OAOS_MAX_DESCRIPTION_LENGTH];
            oaos_snapshot_type_t type;
        } snapshot;
        
        struct {
            oaos_update_config_t config;
        } config;
    } data;
} oaos_update_request_t;

typedef struct {
    uint32_t request_id;
    int32_t result;                     // 0 = success, negative = error
    union {
        struct {
            uint32_t count;
            oaos_update_package_t packages[10];
        } updates;
        
        struct {
            char snapshot_id[OAOS_MAX_SNAPSHOT_ID_LENGTH];
            uint64_t snapshot_size;
        } snapshot;
        
        struct {
            uint32_t count;
            oaos_system_snapshot_t snapshots[20];
        } snapshots;
        
        struct {
            char snapshot_id[OAOS_MAX_SNAPSHOT_ID_LENGTH];
        } install;
        
        oaos_update_context_t status;
        oaos_update_progress_t progress;
    } data;
} oaos_update_response_t;

// Public API functions

/**
 * Initialize update manager client connection
 * @return 0 on success, negative on error
 */
int oaos_update_init(void);

/**
 * Cleanup update manager client connection
 */
void oaos_update_cleanup(void);

/**
 * Check for available updates (Requirement 4.1)
 * @param updates Array to store available updates
 * @param max_updates Maximum number of updates to retrieve
 * @param force_check Force check even if recently checked
 * @return Number of updates found, negative on error
 */
int oaos_update_check_updates(oaos_update_package_t* updates, 
                             uint32_t max_updates,
                             uint32_t force_check);

/**
 * Download update package
 * @param package_id Update package identifier
 * @param download_path Path to store downloaded update
 * @return 0 on success, negative on error
 */
int oaos_update_download(const char* package_id, const char* download_path);

/**
 * Install update package with rollback support (Requirement 4.2)
 * @param package_id Update package identifier
 * @param update_path Path to update package
 * @param create_snapshot Create snapshot before installation
 * @param snapshot_id Buffer to store created snapshot ID
 * @return 0 on success, negative on error
 */
int oaos_update_install(const char* package_id, const char* update_path,
                       uint32_t create_snapshot, char* snapshot_id);

/**
 * Rollback to previous system snapshot (Requirement 4.2)
 * @param snapshot_id Snapshot identifier to rollback to
 * @return 0 on success, negative on error
 */
int oaos_update_rollback(const char* snapshot_id);

/**
 * Create system snapshot
 * @param description Snapshot description
 * @param type Snapshot type
 * @param snapshot_id Buffer to store created snapshot ID
 * @return 0 on success, negative on error
 */
int oaos_update_create_snapshot(const char* description, 
                               oaos_snapshot_type_t type,
                               char* snapshot_id);

/**
 * List available system snapshots
 * @param snapshots Array to store snapshots
 * @param max_snapshots Maximum number of snapshots to retrieve
 * @return Number of snapshots found, negative on error
 */
int oaos_update_list_snapshots(oaos_system_snapshot_t* snapshots,
                              uint32_t max_snapshots);

/**
 * Delete system snapshot
 * @param snapshot_id Snapshot identifier to delete
 * @return 0 on success, negative on error
 */
int oaos_update_delete_snapshot(const char* snapshot_id);

/**
 * Get update manager status
 * @param status Pointer to store status information
 * @return 0 on success, negative on error
 */
int oaos_update_get_status(oaos_update_context_t* status);

/**
 * Get update progress information
 * @param progress Pointer to store progress information
 * @return 0 on success, negative on error
 */
int oaos_update_get_progress(oaos_update_progress_t* progress);

/**
 * Set update configuration
 * @param config Update configuration
 * @return 0 on success, negative on error
 */
int oaos_update_set_config(const oaos_update_config_t* config);

/**
 * Get update configuration
 * @param config Pointer to store configuration
 * @return 0 on success, negative on error
 */
int oaos_update_get_config(oaos_update_config_t* config);

/**
 * Cancel ongoing update operation
 * @return 0 on success, negative on error
 */
int oaos_update_cancel(void);

// Utility functions

/**
 * Convert update type to string
 * @param type Update type
 * @return String representation of the type
 */
const char* oaos_update_type_to_string(oaos_update_type_t type);

/**
 * Convert update priority to string
 * @param priority Update priority
 * @return String representation of the priority
 */
const char* oaos_update_priority_to_string(oaos_update_priority_t priority);

/**
 * Convert update state to string
 * @param state Update state
 * @return String representation of the state
 */
const char* oaos_update_state_to_string(oaos_update_state_t state);

/**
 * Convert snapshot type to string
 * @param type Snapshot type
 * @return String representation of the type
 */
const char* oaos_snapshot_type_to_string(oaos_snapshot_type_t type);

/**
 * Verify update package integrity
 * @param update_path Path to update package
 * @param signature Expected signature
 * @return 0 if valid, negative on error
 */
int oaos_update_verify_package(const char* update_path, const char* signature);

/**
 * Calculate delta update size
 * @param old_version Current system version
 * @param new_version Target system version
 * @return Estimated delta size in bytes, negative on error
 */
int64_t oaos_update_calculate_delta_size(const char* old_version, 
                                        const char* new_version);

/**
 * Check if system requires reboot for pending updates
 * @return 1 if reboot required, 0 if not, negative on error
 */
int oaos_update_reboot_required(void);

/**
 * Get system version information
 * @param version Buffer to store version string
 * @param version_size Size of version buffer
 * @return 0 on success, negative on error
 */
int oaos_update_get_system_version(char* version, size_t version_size);

/**
 * Format bytes to human readable string
 * @param bytes Number of bytes
 * @param buffer Buffer to store formatted string
 * @param buffer_size Size of buffer
 * @return Formatted string
 */
const char* oaos_update_format_bytes(uint64_t bytes, char* buffer, size_t buffer_size);

/**
 * Format time duration to human readable string
 * @param seconds Duration in seconds
 * @param buffer Buffer to store formatted string
 * @param buffer_size Size of buffer
 * @return Formatted string
 */
const char* oaos_update_format_duration(uint32_t seconds, char* buffer, size_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif // OAOS_UPDATE_H