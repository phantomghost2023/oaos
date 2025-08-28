#pragma once

#include "oaos/common.h"

#ifdef __cplusplus
extern "C" {
#endif

// Privacy Manager for Open Android OS

// Permission types
typedef enum {
    OAOS_PERMISSION_CAMERA = 1,
    OAOS_PERMISSION_MICROPHONE = 2,
    OAOS_PERMISSION_LOCATION = 3,
    OAOS_PERMISSION_CONTACTS = 4,
    OAOS_PERMISSION_SMS = 5,
    OAOS_PERMISSION_PHONE = 6,
    OAOS_PERMISSION_STORAGE = 7,
    OAOS_PERMISSION_NETWORK = 8,
    OAOS_PERMISSION_SENSORS = 9,
    OAOS_PERMISSION_CALENDAR = 10,
    OAOS_PERMISSION_CALL_LOG = 11
} oaos_permission_type_t;

// Permission states
typedef enum {
    OAOS_PERMISSION_DENIED = 0,
    OAOS_PERMISSION_GRANTED = 1,
    OAOS_PERMISSION_GRANTED_ONCE = 2,
    OAOS_PERMISSION_ASK_ALWAYS = 3
} oaos_permission_state_t;

// Data access event types
typedef enum {
    OAOS_DATA_ACCESS_READ = 1,
    OAOS_DATA_ACCESS_WRITE = 2,
    OAOS_DATA_ACCESS_DELETE = 3,
    OAOS_DATA_ACCESS_SHARE = 4
} oaos_data_access_type_t;

// Application identifier
typedef struct {
    char package_name[256];
    oaos_uuid_t app_uuid;
    unsigned int uid;
    unsigned int gid;
} oaos_app_id_t;

// Permission request
typedef struct {
    oaos_app_id_t app_id;
    oaos_permission_type_t permission;
    const char* reason;
    bool required;
    uint64_t timestamp;
} oaos_permission_request_t;

// Data access event
typedef struct {
    oaos_app_id_t app_id;
    oaos_permission_type_t permission;
    oaos_data_access_type_t access_type;
    const char* data_description;
    size_t data_size;
    uint64_t timestamp;
    bool allowed;
} oaos_data_access_event_t;

// Privacy settings
typedef struct {
    bool analytics_enabled;
    bool crash_reporting_enabled;
    bool location_history_enabled;
    bool ad_personalization_enabled;
    unsigned int data_retention_days;
    bool require_explicit_consent;
} oaos_privacy_settings_t;

// Consent record
typedef struct {
    oaos_app_id_t app_id;
    oaos_permission_type_t permission;
    oaos_permission_state_t state;
    uint64_t granted_timestamp;
    uint64_t expires_timestamp;
    const char* consent_text;
    bool user_initiated;
} oaos_consent_record_t;

// Privacy Manager API
oaos_result_t oaos_privacy_init(void);
oaos_result_t oaos_privacy_cleanup(void);

// Permission management
oaos_result_t oaos_privacy_request_permission(const oaos_permission_request_t* request,
                                              oaos_permission_state_t* result);
oaos_result_t oaos_privacy_check_permission(const oaos_app_id_t* app_id,
                                            oaos_permission_type_t permission,
                                            oaos_permission_state_t* state);
oaos_result_t oaos_privacy_grant_permission(const oaos_app_id_t* app_id,
                                            oaos_permission_type_t permission,
                                            oaos_permission_state_t state);
oaos_result_t oaos_privacy_revoke_permission(const oaos_app_id_t* app_id,
                                             oaos_permission_type_t permission);

// Data access monitoring
oaos_result_t oaos_privacy_log_data_access(const oaos_data_access_event_t* event);
oaos_result_t oaos_privacy_get_access_history(const oaos_app_id_t* app_id,
                                              oaos_data_access_event_t** events,
                                              size_t* count);

// Privacy settings
oaos_result_t oaos_privacy_get_settings(oaos_privacy_settings_t* settings);
oaos_result_t oaos_privacy_set_settings(const oaos_privacy_settings_t* settings);

// Consent management
oaos_result_t oaos_privacy_record_consent(const oaos_consent_record_t* consent);
oaos_result_t oaos_privacy_get_consent_records(const oaos_app_id_t* app_id,
                                               oaos_consent_record_t** records,
                                               size_t* count);
oaos_result_t oaos_privacy_revoke_consent(const oaos_app_id_t* app_id,
                                          oaos_permission_type_t permission);

// Privacy dashboard data
typedef struct {
    size_t total_apps;
    size_t apps_with_permissions;
    size_t total_data_accesses_today;
    size_t blocked_accesses_today;
    oaos_permission_type_t most_requested_permission;
    char most_active_app[256];
} oaos_privacy_dashboard_t;

oaos_result_t oaos_privacy_get_dashboard_data(oaos_privacy_dashboard_t* dashboard);

// Utility functions
const char* oaos_privacy_permission_to_string(oaos_permission_type_t permission);
const char* oaos_privacy_state_to_string(oaos_permission_state_t state);

#ifdef __cplusplus
}
#endif