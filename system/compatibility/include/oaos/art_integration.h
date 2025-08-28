/*
 * Open Android OS - Android Runtime (ART) Integration API
 * 
 * Provides Android Runtime integration for running APK files on OAOS
 * with application sandboxing and performance optimization.
 * 
 * Requirements: 3.1, 3.2
 */

#ifndef OAOS_ART_INTEGRATION_H
#define OAOS_ART_INTEGRATION_H

#include <stdint.h>
#include <time.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

// ART integration constants
#define OAOS_ART_API_VERSION 1
#define OAOS_MAX_PACKAGE_NAME_LENGTH 256
#define OAOS_MAX_ACTIVITY_NAME_LENGTH 256
#define OAOS_MAX_VERSION_NAME_LENGTH 64
#define OAOS_MAX_PATH_LENGTH 512

// Application states
typedef enum {
    OAOS_APP_STATE_INSTALLED = 0,   // Installed but not running
    OAOS_APP_STATE_RUNNING = 1,     // Currently running
    OAOS_APP_STATE_PAUSED = 2,      // Paused (background)
    OAOS_APP_STATE_STOPPED = 3,     // Stopped
    OAOS_APP_STATE_CRASHED = 4      // Crashed
} oaos_app_state_t;

// APK installation types
typedef enum {
    OAOS_INSTALL_TYPE_USER = 0,     // User application
    OAOS_INSTALL_TYPE_SYSTEM = 1,   // System application
    OAOS_INSTALL_TYPE_PRIVILEGED = 2 // Privileged system application
} oaos_install_type_t;

// Request types for ART integration service
typedef enum {
    OAOS_ART_INSTALL_APK = 0,       // Install APK package
    OAOS_ART_UNINSTALL_APK = 1,     // Uninstall APK package
    OAOS_ART_LAUNCH_APP = 2,        // Launch Android application
    OAOS_ART_STOP_APP = 3,          // Stop Android application
    OAOS_ART_LIST_PACKAGES = 4,     // List installed packages
    OAOS_ART_LIST_PROCESSES = 5,    // List running processes
    OAOS_ART_GET_STATUS = 6,        // Get ART integration status
    OAOS_ART_OPTIMIZE_APP = 7,      // Optimize application
    OAOS_ART_CLEAR_DATA = 8         // Clear application data
} oaos_art_request_type_t;

// Application permissions structure
typedef struct {
    uint32_t internet;              // Network access
    uint32_t read_external_storage; // Read external storage
    uint32_t write_external_storage; // Write external storage
    uint32_t camera;                // Camera access
    uint32_t microphone;            // Microphone access
    uint32_t location;              // Location access
    uint32_t contacts;              // Contacts access
    uint32_t phone;                 // Phone access
    uint32_t sms;                   // SMS access
    uint32_t calendar;              // Calendar access
    uint32_t call_log;              // Call log access
    uint32_t sensors;               // Sensors access
    uint32_t bluetooth;             // Bluetooth access
    uint32_t nfc;                   // NFC access
    uint32_t admin;                 // Device admin
    uint32_t system_alert_window;   // System alert window
} oaos_app_permissions_t;

// Sandbox profile for Android apps
typedef struct {
    uint32_t network_access;        // Network access permissions
    uint32_t filesystem_access;     // Filesystem access permissions
    uint32_t device_access;         // Device access permissions
    uint32_t ipc_access;           // Inter-process communication permissions
    char allowed_paths[10][256];    // Allowed filesystem paths
    char denied_paths[10][256];     // Explicitly denied paths
    uint32_t memory_limit_mb;       // Memory usage limit in MB
    uint32_t cpu_limit_percent;     // CPU usage limit as percentage
    uint32_t network_quota_mb;      // Network usage quota in MB
    uint32_t storage_quota_mb;      // Storage usage quota in MB
} oaos_sandbox_profile_t;

// APK package information
typedef struct {
    char package_name[OAOS_MAX_PACKAGE_NAME_LENGTH];
    char version_name[OAOS_MAX_VERSION_NAME_LENGTH];
    int version_code;
    char apk_path[OAOS_MAX_PATH_LENGTH];
    char data_dir[OAOS_MAX_PATH_LENGTH];
    char native_lib_dir[OAOS_MAX_PATH_LENGTH];
    oaos_app_permissions_t permissions;
    oaos_sandbox_profile_t sandbox_profile;
    time_t installed_time;
    time_t last_used_time;
    uint64_t apk_size_bytes;
    uint64_t data_size_bytes;
    uint32_t uid;
    uint32_t gid;
    oaos_install_type_t install_type;
    uint32_t is_system_app;
    uint32_t is_enabled;
} oaos_apk_package_t;

// Android process information
typedef struct {
    pid_t pid;
    char package_name[OAOS_MAX_PACKAGE_NAME_LENGTH];
    char process_name[OAOS_MAX_PACKAGE_NAME_LENGTH];
    char activity_name[OAOS_MAX_ACTIVITY_NAME_LENGTH];
    uint32_t uid;
    uint32_t gid;
    time_t started_time;
    oaos_app_state_t state;
    uint64_t memory_usage_kb;
    uint32_t cpu_usage_percent;
    uint32_t thread_count;
} oaos_android_process_t;

// ART integration context
typedef struct {
    uint32_t initialized;
    uint32_t art_loaded;
    uint32_t packages_installed;
    uint32_t processes_running;
    char art_version[64];
    char android_api_level[16];
    uint64_t total_memory_usage_kb;
    uint32_t optimization_enabled;
    time_t last_gc_time;
    uint32_t gc_count;
} oaos_art_context_t;

// Request/Response structures for IPC
typedef struct {
    uint32_t request_id;
    oaos_art_request_type_t type;
    union {
        struct {
            char apk_path[OAOS_MAX_PATH_LENGTH];
            char package_name[OAOS_MAX_PACKAGE_NAME_LENGTH];
            oaos_install_type_t install_type;
            uint32_t replace_existing;
        } install;
        
        struct {
            char package_name[OAOS_MAX_PACKAGE_NAME_LENGTH];
            uint32_t keep_data;
        } uninstall;
        
        struct {
            char package_name[OAOS_MAX_PACKAGE_NAME_LENGTH];
            char activity_name[OAOS_MAX_ACTIVITY_NAME_LENGTH];
            char intent_action[256];
            char intent_data[512];
        } launch;
        
        struct {
            char package_name[OAOS_MAX_PACKAGE_NAME_LENGTH];
            pid_t pid;
            uint32_t force_stop;
        } stop;
        
        struct {
            char package_name[OAOS_MAX_PACKAGE_NAME_LENGTH];
            uint32_t full_optimization;
        } optimize;
        
        struct {
            char package_name[OAOS_MAX_PACKAGE_NAME_LENGTH];
            uint32_t clear_cache;
            uint32_t clear_user_data;
        } clear_data;
    } data;
} oaos_art_request_t;

typedef struct {
    uint32_t request_id;
    int32_t result;                 // 0 = success, negative = error
    union {
        struct {
            uint32_t count;
            oaos_apk_package_t packages[50];
        } packages;
        
        struct {
            uint32_t count;
            oaos_android_process_t processes[100];
        } processes;
        
        struct {
            pid_t pid;
            uint32_t uid;
            char data_dir[OAOS_MAX_PATH_LENGTH];
        } launch;
        
        oaos_art_context_t status;
    } data;
} oaos_art_response_t;

// Public API functions

/**
 * Initialize ART integration client connection
 * @return 0 on success, negative on error
 */
int oaos_art_init(void);

/**
 * Cleanup ART integration client connection
 */
void oaos_art_cleanup(void);

/**
 * Install APK package (Requirement 3.1)
 * @param apk_path Path to the APK file
 * @param package_name Package name (optional, can be NULL)
 * @param install_type Installation type
 * @return 0 on success, negative on error
 */
int oaos_art_install_apk(const char* apk_path, 
                        const char* package_name,
                        oaos_install_type_t install_type);

/**
 * Uninstall APK package
 * @param package_name Package name to uninstall
 * @param keep_data Whether to keep application data
 * @return 0 on success, negative on error
 */
int oaos_art_uninstall_apk(const char* package_name, uint32_t keep_data);

/**
 * Launch Android application (Requirement 3.1)
 * @param package_name Package name to launch
 * @param activity_name Activity name to start
 * @param pid Pointer to store process ID
 * @return 0 on success, negative on error
 */
int oaos_art_launch_app(const char* package_name, 
                       const char* activity_name,
                       pid_t* pid);

/**
 * Stop Android application
 * @param package_name Package name to stop
 * @param force_stop Whether to force stop
 * @return 0 on success, negative on error
 */
int oaos_art_stop_app(const char* package_name, uint32_t force_stop);

/**
 * List installed APK packages
 * @param packages Array to store package information
 * @param max_packages Maximum number of packages to retrieve
 * @return Number of packages found, negative on error
 */
int oaos_art_list_packages(oaos_apk_package_t* packages, uint32_t max_packages);

/**
 * List running Android processes
 * @param processes Array to store process information
 * @param max_processes Maximum number of processes to retrieve
 * @return Number of processes found, negative on error
 */
int oaos_art_list_processes(oaos_android_process_t* processes, uint32_t max_processes);

/**
 * Get ART integration status
 * @param status Pointer to store status information
 * @return 0 on success, negative on error
 */
int oaos_art_get_status(oaos_art_context_t* status);

/**
 * Optimize Android application
 * @param package_name Package name to optimize
 * @param full_optimization Whether to perform full optimization
 * @return 0 on success, negative on error
 */
int oaos_art_optimize_app(const char* package_name, uint32_t full_optimization);

/**
 * Clear application data
 * @param package_name Package name
 * @param clear_cache Whether to clear cache
 * @param clear_user_data Whether to clear user data
 * @return 0 on success, negative on error
 */
int oaos_art_clear_data(const char* package_name, 
                       uint32_t clear_cache, 
                       uint32_t clear_user_data);

// Utility functions

/**
 * Parse APK file and extract metadata
 * @param apk_path Path to APK file
 * @param package Pointer to store package information
 * @return 0 on success, negative on error
 */
int oaos_art_parse_apk(const char* apk_path, oaos_apk_package_t* package);

/**
 * Verify APK signature and integrity
 * @param apk_path Path to APK file
 * @return 0 if valid, negative on error
 */
int oaos_art_verify_apk(const char* apk_path);

/**
 * Get default sandbox profile for application type
 * @param install_type Application installation type
 * @param profile Pointer to store default profile
 * @return 0 on success, negative on error
 */
int oaos_art_get_default_sandbox_profile(oaos_install_type_t install_type,
                                        oaos_sandbox_profile_t* profile);

/**
 * Check if package is installed
 * @param package_name Package name to check
 * @return 1 if installed, 0 if not, negative on error
 */
int oaos_art_is_package_installed(const char* package_name);

/**
 * Get package information
 * @param package_name Package name
 * @param package Pointer to store package information
 * @return 0 on success, negative on error
 */
int oaos_art_get_package_info(const char* package_name, oaos_apk_package_t* package);

/**
 * Convert app state to string
 * @param state Application state
 * @return String representation of the state
 */
const char* oaos_app_state_to_string(oaos_app_state_t state);

/**
 * Convert install type to string
 * @param type Installation type
 * @return String representation of the type
 */
const char* oaos_install_type_to_string(oaos_install_type_t type);

/**
 * Format memory size to human readable string
 * @param kb_size Size in kilobytes
 * @param buffer Buffer to store formatted string
 * @param buffer_size Size of buffer
 * @return Formatted string
 */
const char* oaos_art_format_memory(uint64_t kb_size, char* buffer, size_t buffer_size);

/**
 * Get Android API level string
 * @return Android API level supported by ART integration
 */
const char* oaos_art_get_api_level(void);

/**
 * Check if ART runtime is loaded and ready
 * @return 1 if ready, 0 if not
 */
int oaos_art_is_ready(void);

/**
 * Trigger garbage collection for all Android processes
 * @return 0 on success, negative on error
 */
int oaos_art_trigger_gc(void);

/**
 * Get system-wide Android app statistics
 * @param total_packages Pointer to store total package count
 * @param running_processes Pointer to store running process count
 * @param memory_usage_kb Pointer to store total memory usage
 * @return 0 on success, negative on error
 */
int oaos_art_get_statistics(uint32_t* total_packages, 
                           uint32_t* running_processes,
                           uint64_t* memory_usage_kb);

#ifdef __cplusplus
}
#endif

#endif // OAOS_ART_INTEGRATION_H