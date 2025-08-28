#ifndef OAOS_MICROG_H
#define OAOS_MICROG_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Location Services API
typedef struct {
    double latitude;
    double longitude;
    double altitude;
    float accuracy;
    int64_t timestamp;
} oaos_location_t;

typedef struct {
    int priority;
    int64_t interval;
    int64_t fastest_interval;
    float smallest_displacement;
} oaos_location_request_t;

typedef void (*oaos_location_callback_t)(const oaos_location_t* location, void* user_data);

// Push Notification API
typedef struct {
    char* token;
    char* app_id;
    char* sender_id;
} oaos_push_registration_t;

typedef struct {
    char* title;
    char* body;
    char* data;
    int priority;
    int64_t timestamp;
} oaos_push_message_t;

typedef void (*oaos_push_callback_t)(const oaos_push_message_t* message, void* user_data);

// Account Management API
typedef struct {
    char* account_name;
    char* account_type;
    char* auth_token;
    bool is_authenticated;
} oaos_account_t;

typedef struct {
    char* scope;
    char* auth_token_type;
    bool invalidate_cache;
} oaos_auth_request_t;

// Core microG Service API
int oaos_microg_init(void);
void oaos_microg_cleanup(void);
bool oaos_microg_is_available(void);

// Location Services
int oaos_location_request_updates(const oaos_location_request_t* request,
                                  oaos_location_callback_t callback,
                                  void* user_data);
int oaos_location_remove_updates(oaos_location_callback_t callback);
int oaos_location_get_last_known(oaos_location_t* location);
bool oaos_location_is_enabled(void);
int oaos_location_set_enabled(bool enabled);

// Push Notifications
int oaos_push_register(const char* app_id, const char* sender_id,
                       oaos_push_registration_t** registration);
int oaos_push_unregister(const char* app_id);
int oaos_push_set_callback(oaos_push_callback_t callback, void* user_data);
int oaos_push_send_upstream(const char* app_id, const char* message_id,
                           const char* data);

// Account Management
int oaos_account_add(const char* account_name, const char* account_type,
                     const char* password);
int oaos_account_remove(const char* account_name, const char* account_type);
int oaos_account_list(oaos_account_t** accounts, int* count);
int oaos_account_get_auth_token(const char* account_name,
                                const oaos_auth_request_t* request,
                                char** auth_token);
int oaos_account_invalidate_token(const char* account_name, const char* token);

// Google Play Services Compatibility
bool oaos_gms_is_available(void);
int oaos_gms_get_version(void);
const char* oaos_gms_get_package_name(void);

// Error codes
#define OAOS_MICROG_SUCCESS           0
#define OAOS_MICROG_ERROR_INIT       -1
#define OAOS_MICROG_ERROR_PERMISSION -2
#define OAOS_MICROG_ERROR_NETWORK    -3
#define OAOS_MICROG_ERROR_AUTH       -4
#define OAOS_MICROG_ERROR_NOT_FOUND  -5
#define OAOS_MICROG_ERROR_INVALID    -6

#ifdef __cplusplus
}
#endif

#endif // OAOS_MICROG_H