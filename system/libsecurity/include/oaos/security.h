/*
 * Open Android OS Security Manager API
 * 
 * Provides security services including malware scanning, sandboxing,
 * system integrity verification, and security event monitoring.
 * 
 * Requirements: 6.1, 6.2, 6.4
 */

#ifndef OAOS_SECURITY_H
#define OAOS_SECURITY_H

#include <stdint.h>
#include <time.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

// Security service constants
#define OAOS_SECURITY_API_VERSION 1
#define OAOS_MAX_APP_ID_LENGTH 256
#define OAOS_MAX_PATH_LENGTH 512
#define OAOS_MAX_HASH_LENGTH 65
#define OAOS_MAX_THREAT_NAME_LENGTH 128

// Security levels
typedef enum {
    OAOS_SECURITY_LEVEL_INFO = 0,
    OAOS_SECURITY_LEVEL_WARNING = 1,
    OAOS_SECURITY_LEVEL_ERROR = 2,
    OAOS_SECURITY_LEVEL_CRITICAL = 3
} oaos_security_level_t;

// Threat levels for malware detection
typedef enum {
    OAOS_THREAT_NONE = 0,
    OAOS_THREAT_LOW = 1,
    OAOS_THREAT_MEDIUM = 2,
    OAOS_THREAT_HIGH = 3,
    OAOS_THREAT_CRITICAL = 4
} oaos_threat_level_t;

// Security event types
typedef enum {
    OAOS_SECURITY_EVENT_SERVICE_START = 0,
    OAOS_SECURITY_EVENT_SERVICE_STOP = 1,
    OAOS_SECURITY_EVENT_MALWARE_DETECTED = 2,
    OAOS_SECURITY_EVENT_APP_SCANNED = 3,
    OAOS_SECURITY_EVENT_SANDBOX_CREATED = 4,
    OAOS_SECURITY_EVENT_SANDBOX_VIOLATION = 5,
    OAOS_SECURITY_EVENT_INTEGRITY_CHECK = 6,
    OAOS_SECURITY_EVENT_INTEGRITY_FAILURE = 7,
    OAOS_SECURITY_EVENT_VPN_CONNECTED = 8,
    OAOS_SECURITY_EVENT_VPN_DISCONNECTED = 9,
    OAOS_SECURITY_EVENT_DNS_CONFIGURED = 10,
    OAOS_SECURITY_EVENT_DB_UPDATE = 11,
    OAOS_SECURITY_EVENT_SUSPICIOUS_ACTIVITY = 12
} oaos_security_event_type_t;

// Scan status results
typedef enum {
    OAOS_SCAN_CLEAN = 0,
    OAOS_SCAN_MALWARE_DETECTED = 1,
    OAOS_SCAN_SUSPICIOUS = 2,
    OAOS_SCAN_ERROR = 3,
    OAOS_SCAN_IN_PROGRESS = 4
} oaos_scan_status_t;

// Request types for security service
typedef enum {
    OAOS_SECURITY_SCAN_APP = 0,
    OAOS_SECURITY_CREATE_SANDBOX = 1,
    OAOS_SECURITY_DESTROY_SANDBOX = 2,
    OAOS_SECURITY_VERIFY_INTEGRITY = 3,
    OAOS_SECURITY_SETUP_VPN = 4,
    OAOS_SECURITY_GET_EVENTS = 5,
    OAOS_SECURITY_UPDATE_SIGNATURES = 6,
    OAOS_SECURITY_GET_STATUS = 7
} oaos_security_request_type_t;

// Sandbox profile configuration
typedef struct {
    uint32_t network_access;        // Network access permissions
    uint32_t filesystem_access;     // Filesystem access permissions
    uint32_t device_access;         // Device access permissions (camera, mic, etc.)
    uint32_t ipc_access;           // Inter-process communication permissions
    char allowed_paths[10][256];    // Allowed filesystem paths
    char denied_paths[10][256];     // Explicitly denied paths
    uint32_t memory_limit_mb;       // Memory usage limit in MB
    uint32_t cpu_limit_percent;     // CPU usage limit as percentage
} oaos_sandbox_profile_t;

// Scan result structure
typedef struct {
    oaos_scan_status_t status;
    oaos_threat_level_t threat_level;
    char app_path[OAOS_MAX_PATH_LENGTH];
    char threat_name[OAOS_MAX_THREAT_NAME_LENGTH];
    char file_hash[OAOS_MAX_HASH_LENGTH];
    time_t scan_time;
    uint32_t scan_duration_ms;
} oaos_scan_result_t;

// Security event structure
typedef struct {
    time_t timestamp;
    oaos_security_event_type_t type;
    char source[256];
    char description[512];
    oaos_security_level_t severity;
} oaos_security_event_t;

// VPN configuration
typedef struct {
    char server_address[256];
    uint16_t server_port;
    char protocol[16];              // "openvpn", "wireguard", etc.
    char username[128];
    char password[128];
    char certificate_path[512];
    uint32_t auto_connect;
    uint32_t kill_switch;           // Block traffic if VPN disconnects
} oaos_vpn_config_t;

// Security manager context
typedef struct {
    uint32_t initialized;
    uint32_t malware_db_loaded;
    uint32_t selinux_enabled;
    uint32_t vpn_active;
    uint32_t secure_dns_enabled;
    time_t last_integrity_check;
    uint32_t active_sandboxes;
    uint32_t total_scans;
    uint32_t malware_detected;
} oaos_security_context_t;

// Request/Response structures for IPC
typedef struct {
    uint32_t request_id;
    oaos_security_request_type_t type;
    union {
        struct {
            char app_path[OAOS_MAX_PATH_LENGTH];
            uint32_t deep_scan;
        } scan;
        
        struct {
            char app_id[OAOS_MAX_APP_ID_LENGTH];
            oaos_sandbox_profile_t profile;
        } sandbox;
        
        struct {
            oaos_vpn_config_t config;
        } vpn;
        
        struct {
            uint32_t max_events;
            oaos_security_level_t min_severity;
        } events;
    } data;
} oaos_security_request_t;

typedef struct {
    uint32_t request_id;
    int32_t result;                 // 0 = success, negative = error
    union {
        oaos_scan_result_t scan_result;
        oaos_security_context_t status;
        struct {
            uint32_t count;
            oaos_security_event_t events[50];
        } events;
    } data;
} oaos_security_response_t;

// Public API functions

/**
 * Initialize security manager client connection
 * @return 0 on success, negative on error
 */
int oaos_security_init(void);

/**
 * Cleanup security manager client connection
 */
void oaos_security_cleanup(void);

/**
 * Scan an application for malware (Requirement 6.2)
 * @param app_path Path to the application file
 * @param result Pointer to store scan results
 * @return 0 on success, negative on error
 */
int oaos_security_scan_app(const char* app_path, oaos_scan_result_t* result);

/**
 * Create a sandbox for an application
 * @param app_id Application identifier
 * @param profile Sandbox configuration profile
 * @return 0 on success, negative on error
 */
int oaos_security_create_sandbox(const char* app_id, 
                                const oaos_sandbox_profile_t* profile);

/**
 * Destroy an application sandbox
 * @param app_id Application identifier
 * @return 0 on success, negative on error
 */
int oaos_security_destroy_sandbox(const char* app_id);

/**
 * Verify system integrity (Requirement 6.1)
 * @return 0 if integrity is good, negative on failure
 */
int oaos_security_verify_integrity(void);

/**
 * Setup VPN connection (Requirement 6.3)
 * @param config VPN configuration
 * @return 0 on success, negative on error
 */
int oaos_security_setup_vpn(const oaos_vpn_config_t* config);

/**
 * Get recent security events (Requirement 6.4)
 * @param events Array to store events
 * @param max_events Maximum number of events to retrieve
 * @param min_severity Minimum severity level to include
 * @return Number of events retrieved, negative on error
 */
int oaos_security_get_events(oaos_security_event_t* events, 
                            uint32_t max_events,
                            oaos_security_level_t min_severity);

/**
 * Get security manager status
 * @param status Pointer to store status information
 * @return 0 on success, negative on error
 */
int oaos_security_get_status(oaos_security_context_t* status);

/**
 * Update malware signature database
 * @param db_path Path to new signature database
 * @return 0 on success, negative on error
 */
int oaos_security_update_signatures(const char* db_path);

// Utility functions

/**
 * Calculate SHA-256 hash of a file
 * @param file_path Path to the file
 * @param hash_output Buffer to store hex-encoded hash (65 bytes)
 * @return 0 on success, negative on error
 */
int calculate_file_hash(const char* file_path, char* hash_output);

/**
 * Check if SELinux is enabled and enforcing
 * @return 1 if enabled and enforcing, 0 otherwise
 */
int oaos_security_selinux_status(void);

/**
 * Get default sandbox profile for application type
 * @param app_type Application type ("system", "user", "untrusted")
 * @param profile Pointer to store default profile
 * @return 0 on success, negative on error
 */
int oaos_security_get_default_profile(const char* app_type, 
                                     oaos_sandbox_profile_t* profile);

/**
 * Convert security level to string
 * @param level Security level
 * @return String representation of the level
 */
const char* oaos_security_level_to_string(oaos_security_level_t level);

/**
 * Convert threat level to string
 * @param level Threat level
 * @return String representation of the level
 */
const char* oaos_threat_level_to_string(oaos_threat_level_t level);

/**
 * Convert security event type to string
 * @param type Event type
 * @return String representation of the event type
 */
const char* oaos_security_event_type_to_string(oaos_security_event_type_t type);

#ifdef __cplusplus
}
#endif

#endif // OAOS_SECURITY_H