#include "oaos/microg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>

// Client library for applications to use microG services
// This provides a simplified interface for common operations

typedef struct {
    void* handle;
    bool initialized;
} microg_client_t;

static microg_client_t g_client = {0};

// Convenience functions for common use cases
int oaos_microg_client_init(void) {
    if (g_client.initialized) {
        return OAOS_MICROG_SUCCESS;
    }
    
    int result = oaos_microg_init();
    if (result == OAOS_MICROG_SUCCESS) {
        g_client.initialized = true;
    }
    
    return result;
}

void oaos_microg_client_cleanup(void) {
    if (g_client.initialized) {
        oaos_microg_cleanup();
        g_client.initialized = false;
    }
}

// Simplified location API
typedef struct {
    oaos_location_callback_t user_callback;
    void* user_data;
} location_wrapper_t;

static void location_callback_wrapper(const oaos_location_t* location, void* user_data) {
    location_wrapper_t* wrapper = (location_wrapper_t*)user_data;
    if (wrapper && wrapper->user_callback) {
        wrapper->user_callback(location, wrapper->user_data);
    }
}

int oaos_microg_request_location_updates(oaos_location_callback_t callback, void* user_data) {
    if (!callback) {
        return OAOS_MICROG_ERROR_INVALID;
    }
    
    // Create default location request
    oaos_location_request_t request = {
        .priority = 1,           // High accuracy
        .interval = 10000,       // 10 seconds
        .fastest_interval = 5000, // 5 seconds
        .smallest_displacement = 10.0f // 10 meters
    };
    
    return oaos_location_request_updates(&request, callback, user_data);
}

int oaos_microg_get_current_location(oaos_location_t* location) {
    return oaos_location_get_last_known(location);
}

// Simplified push notification API
static oaos_push_callback_t g_user_push_callback = NULL;
static void* g_user_push_data = NULL;

static void push_callback_wrapper(const oaos_push_message_t* message, void* user_data) {
    (void)user_data;
    if (g_user_push_callback) {
        g_user_push_callback(message, g_user_push_data);
    }
}

int oaos_microg_register_for_push(const char* app_id, const char* sender_id, 
                                  char** token) {
    if (!app_id || !sender_id || !token) {
        return OAOS_MICROG_ERROR_INVALID;
    }
    
    oaos_push_registration_t* registration = NULL;
    int result = oaos_push_register(app_id, sender_id, &registration);
    
    if (result == OAOS_MICROG_SUCCESS && registration) {
        *token = strdup(registration->token);
        
        // Free registration structure
        free(registration->token);
        free(registration->app_id);
        free(registration->sender_id);
        free(registration);
    }
    
    return result;
}

int oaos_microg_set_push_callback(oaos_push_callback_t callback, void* user_data) {
    g_user_push_callback = callback;
    g_user_push_data = user_data;
    return oaos_push_set_callback(push_callback_wrapper, NULL);
}

// Simplified account management API
int oaos_microg_add_google_account(const char* email, const char* password) {
    return oaos_account_add(email, "com.google", password);
}

int oaos_microg_get_google_auth_token(const char* email, const char* scope, 
                                      char** token) {
    if (!email || !scope || !token) {
        return OAOS_MICROG_ERROR_INVALID;
    }
    
    oaos_auth_request_t request = {
        .scope = (char*)scope,
        .auth_token_type = "oauth2",
        .invalidate_cache = false
    };
    
    return oaos_account_get_auth_token(email, &request, token);
}

// Google Play Services compatibility helpers
bool oaos_microg_check_play_services(void) {
    return oaos_gms_is_available();
}

int oaos_microg_get_play_services_version(void) {
    return oaos_gms_get_version();
}

// Utility functions
const char* oaos_microg_error_string(int error_code) {
    switch (error_code) {
        case OAOS_MICROG_SUCCESS:
            return "Success";
        case OAOS_MICROG_ERROR_INIT:
            return "Initialization error";
        case OAOS_MICROG_ERROR_PERMISSION:
            return "Permission denied";
        case OAOS_MICROG_ERROR_NETWORK:
            return "Network error";
        case OAOS_MICROG_ERROR_AUTH:
            return "Authentication error";
        case OAOS_MICROG_ERROR_NOT_FOUND:
            return "Not found";
        case OAOS_MICROG_ERROR_INVALID:
            return "Invalid parameter";
        default:
            return "Unknown error";
    }
}

void oaos_microg_free_location(oaos_location_t* location) {
    // Location structure doesn't contain allocated memory
    (void)location;
}

void oaos_microg_free_push_message(oaos_push_message_t* message) {
    if (message) {
        free(message->title);
        free(message->body);
        free(message->data);
        memset(message, 0, sizeof(oaos_push_message_t));
    }
}

void oaos_microg_free_account_list(oaos_account_t* accounts, int count) {
    if (accounts) {
        for (int i = 0; i < count; i++) {
            free(accounts[i].account_name);
            free(accounts[i].account_type);
            free(accounts[i].auth_token);
        }
        free(accounts);
    }
}

// Configuration and debugging
int oaos_microg_set_log_level(int level) {
    // In a real implementation, this would set the logging level
    printf("Setting microG log level to %d\n", level);
    return OAOS_MICROG_SUCCESS;
}

int oaos_microg_get_status(char* buffer, size_t buffer_size) {
    if (!buffer || buffer_size == 0) {
        return OAOS_MICROG_ERROR_INVALID;
    }
    
    snprintf(buffer, buffer_size,
        "microG Status:\n"
        "- Initialized: %s\n"
        "- Location Services: %s\n"
        "- Push Notifications: Available\n"
        "- Account Management: Available\n"
        "- Google Play Services: Compatible (v%d)\n",
        oaos_microg_is_available() ? "Yes" : "No",
        oaos_location_is_enabled() ? "Enabled" : "Disabled",
        oaos_gms_get_version()
    );
    
    return OAOS_MICROG_SUCCESS;
}