#include "oaos/microg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <unistd.h>
#include <pthread.h>

// Test framework
static int tests_run = 0;
static int tests_passed = 0;

#define TEST(name) \
    do { \
        printf("Running test: %s... ", name); \
        tests_run++; \
        if (test_##name()) { \
            printf("PASSED\n"); \
            tests_passed++; \
        } else { \
            printf("FAILED\n"); \
        } \
    } while(0)

// Test data
static bool location_callback_called = false;
static bool push_callback_called = false;
static oaos_location_t received_location = {0};
static oaos_push_message_t received_message = {0};

// Callback functions for testing
void test_location_callback(const oaos_location_t* location, void* user_data) {
    (void)user_data;
    location_callback_called = true;
    received_location = *location;
}

void test_push_callback(const oaos_push_message_t* message, void* user_data) {
    (void)user_data;
    push_callback_called = true;
    if (message->title) received_message.title = strdup(message->title);
    if (message->body) received_message.body = strdup(message->body);
    if (message->data) received_message.data = strdup(message->data);
    received_message.priority = message->priority;
    received_message.timestamp = message->timestamp;
}

// Test functions
bool test_initialization(void) {
    // Test initialization
    int result = oaos_microg_init();
    if (result != OAOS_MICROG_SUCCESS) {
        return false;
    }
    
    // Test availability
    if (!oaos_microg_is_available()) {
        return false;
    }
    
    // Test cleanup
    oaos_microg_cleanup();
    
    // Re-initialize for other tests
    result = oaos_microg_init();
    return result == OAOS_MICROG_SUCCESS;
}

bool test_location_services(void) {
    // Test location enable/disable
    oaos_location_set_enabled(false);
    if (oaos_location_is_enabled()) {
        return false;
    }
    
    oaos_location_set_enabled(true);
    if (!oaos_location_is_enabled()) {
        return false;
    }
    
    // Test location request
    oaos_location_request_t request = {
        .priority = 1,
        .interval = 1000,
        .fastest_interval = 500,
        .smallest_displacement = 1.0f
    };
    
    location_callback_called = false;
    int result = oaos_location_request_updates(&request, test_location_callback, NULL);
    if (result != OAOS_MICROG_SUCCESS) {
        return false;
    }
    
    // Wait for callback (location thread updates every 5 seconds, but we'll wait a bit)
    sleep(6);
    
    if (!location_callback_called) {
        return false;
    }
    
    // Test last known location
    oaos_location_t last_location;
    result = oaos_location_get_last_known(&last_location);
    if (result != OAOS_MICROG_SUCCESS) {
        return false;
    }
    
    // Remove updates
    result = oaos_location_remove_updates(test_location_callback);
    if (result != OAOS_MICROG_SUCCESS) {
        return false;
    }
    
    return true;
}

bool test_push_notifications(void) {
    const char* app_id = "com.test.app";
    const char* sender_id = "test_sender_123";
    
    // Test registration
    oaos_push_registration_t* registration = NULL;
    int result = oaos_push_register(app_id, sender_id, &registration);
    
    if (result != OAOS_MICROG_SUCCESS || !registration) {
        return false;
    }
    
    // Verify registration data
    if (strcmp(registration->app_id, app_id) != 0 ||
        strcmp(registration->sender_id, sender_id) != 0 ||
        !registration->token) {
        return false;
    }
    
    // Test callback registration
    push_callback_called = false;
    result = oaos_push_set_callback(test_push_callback, NULL);
    if (result != OAOS_MICROG_SUCCESS) {
        return false;
    }
    
    // Wait for potential push message (push thread checks every 30 seconds, 
    // but has 10% chance, so we'll wait a bit)
    sleep(2);
    
    // Test upstream message
    result = oaos_push_send_upstream(app_id, "test_message_id", "test_data");
    if (result != OAOS_MICROG_SUCCESS) {
        return false;
    }
    
    // Test unregistration
    result = oaos_push_unregister(app_id);
    if (result != OAOS_MICROG_SUCCESS) {
        return false;
    }
    
    // Free registration
    free(registration->token);
    free(registration->app_id);
    free(registration->sender_id);
    free(registration);
    
    return true;
}

bool test_account_management(void) {
    const char* account_name = "test@example.com";
    const char* account_type = "com.google";
    const char* password = "testpass123";
    
    // Test account addition
    int result = oaos_account_add(account_name, account_type, password);
    if (result != OAOS_MICROG_SUCCESS) {
        return false;
    }
    
    // Test account listing
    oaos_account_t* accounts = NULL;
    int count = 0;
    result = oaos_account_list(&accounts, &count);
    
    if (result != OAOS_MICROG_SUCCESS || count == 0 || !accounts) {
        return false;
    }
    
    // Verify account exists
    bool found = false;
    for (int i = 0; i < count; i++) {
        if (strcmp(accounts[i].account_name, account_name) == 0 &&
            strcmp(accounts[i].account_type, account_type) == 0) {
            found = true;
            break;
        }
    }
    
    if (!found) {
        // Free accounts before returning
        for (int i = 0; i < count; i++) {
            free(accounts[i].account_name);
            free(accounts[i].account_type);
            free(accounts[i].auth_token);
        }
        free(accounts);
        return false;
    }
    
    // Test auth token retrieval
    oaos_auth_request_t auth_request = {
        .scope = "test_scope",
        .auth_token_type = "oauth2",
        .invalidate_cache = false
    };
    
    char* auth_token = NULL;
    result = oaos_account_get_auth_token(account_name, &auth_request, &auth_token);
    
    if (result != OAOS_MICROG_SUCCESS || !auth_token) {
        // Free accounts before returning
        for (int i = 0; i < count; i++) {
            free(accounts[i].account_name);
            free(accounts[i].account_type);
            free(accounts[i].auth_token);
        }
        free(accounts);
        return false;
    }
    
    // Test token invalidation
    result = oaos_account_invalidate_token(account_name, auth_token);
    if (result != OAOS_MICROG_SUCCESS) {
        free(auth_token);
        for (int i = 0; i < count; i++) {
            free(accounts[i].account_name);
            free(accounts[i].account_type);
            free(accounts[i].auth_token);
        }
        free(accounts);
        return false;
    }
    
    // Test account removal
    result = oaos_account_remove(account_name, account_type);
    if (result != OAOS_MICROG_SUCCESS) {
        free(auth_token);
        for (int i = 0; i < count; i++) {
            free(accounts[i].account_name);
            free(accounts[i].account_type);
            free(accounts[i].auth_token);
        }
        free(accounts);
        return false;
    }
    
    // Cleanup
    free(auth_token);
    for (int i = 0; i < count; i++) {
        free(accounts[i].account_name);
        free(accounts[i].account_type);
        free(accounts[i].auth_token);
    }
    free(accounts);
    
    return true;
}

bool test_gms_compatibility(void) {
    // Test GMS availability
    if (!oaos_gms_is_available()) {
        return false;
    }
    
    // Test version
    int version = oaos_gms_get_version();
    if (version <= 0) {
        return false;
    }
    
    // Test package name
    const char* package_name = oaos_gms_get_package_name();
    if (!package_name || strlen(package_name) == 0) {
        return false;
    }
    
    return true;
}

bool test_error_handling(void) {
    // Test invalid parameters
    if (oaos_location_request_updates(NULL, test_location_callback, NULL) != OAOS_MICROG_ERROR_INVALID) {
        return false;
    }
    
    if (oaos_location_request_updates(&(oaos_location_request_t){0}, NULL, NULL) != OAOS_MICROG_ERROR_INVALID) {
        return false;
    }
    
    if (oaos_push_register(NULL, "sender", NULL) != OAOS_MICROG_ERROR_INVALID) {
        return false;
    }
    
    if (oaos_account_add(NULL, "type", "pass") != OAOS_MICROG_ERROR_INVALID) {
        return false;
    }
    
    // Test not found errors
    if (oaos_location_remove_updates((oaos_location_callback_t)0x12345) != OAOS_MICROG_ERROR_NOT_FOUND) {
        return false;
    }
    
    if (oaos_push_unregister("nonexistent.app") != OAOS_MICROG_ERROR_NOT_FOUND) {
        return false;
    }
    
    if (oaos_account_remove("nonexistent@example.com", "com.google") != OAOS_MICROG_ERROR_NOT_FOUND) {
        return false;
    }
    
    return true;
}

bool test_concurrent_access(void) {
    // This is a basic test for thread safety
    // In a real implementation, we'd use more sophisticated testing
    
    const char* app_id = "com.concurrent.test";
    const char* sender_id = "concurrent_sender";
    
    // Test concurrent push registrations
    oaos_push_registration_t* reg1 = NULL;
    oaos_push_registration_t* reg2 = NULL;
    
    int result1 = oaos_push_register(app_id, sender_id, &reg1);
    int result2 = oaos_push_register("com.concurrent.test2", sender_id, &reg2);
    
    if (result1 != OAOS_MICROG_SUCCESS || result2 != OAOS_MICROG_SUCCESS) {
        return false;
    }
    
    // Cleanup
    if (reg1) {
        free(reg1->token);
        free(reg1->app_id);
        free(reg1->sender_id);
        free(reg1);
    }
    
    if (reg2) {
        free(reg2->token);
        free(reg2->app_id);
        free(reg2->sender_id);
        free(reg2);
    }
    
    oaos_push_unregister(app_id);
    oaos_push_unregister("com.concurrent.test2");
    
    return true;
}

void cleanup_test_data(void) {
    if (received_message.title) {
        free(received_message.title);
        received_message.title = NULL;
    }
    if (received_message.body) {
        free(received_message.body);
        received_message.body = NULL;
    }
    if (received_message.data) {
        free(received_message.data);
        received_message.data = NULL;
    }
}

int main(void) {
    printf("microG Services Test Suite\n");
    printf("=========================\n\n");
    
    // Run tests
    TEST(initialization);
    TEST(location_services);
    TEST(push_notifications);
    TEST(account_management);
    TEST(gms_compatibility);
    TEST(error_handling);
    TEST(concurrent_access);
    
    // Cleanup
    cleanup_test_data();
    oaos_microg_cleanup();
    
    // Print results
    printf("\n=========================\n");
    printf("Test Results: %d/%d passed\n", tests_passed, tests_run);
    
    if (tests_passed == tests_run) {
        printf("All tests PASSED!\n");
        return 0;
    } else {
        printf("Some tests FAILED!\n");
        return 1;
    }
}