#include "oaos/privacy.h"
#include "oaos/common.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// Test application ID
static const oaos_app_id_t test_app = {
    .package_name = "com.test.app",
    .app_uuid = {{0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 0xde, 0xf0,
                  0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88}},
    .uid = 1000,
    .gid = 1000
};

void test_privacy_initialization(void)
{
    printf("Testing privacy system initialization...\n");
    
    // Test initialization
    oaos_result_t result = oaos_privacy_init();
    assert(result == OAOS_SUCCESS);
    
    // Test double initialization
    result = oaos_privacy_init();
    assert(result == OAOS_SUCCESS);
    
    // Test cleanup
    result = oaos_privacy_cleanup();
    assert(result == OAOS_SUCCESS);
    
    // Test double cleanup
    result = oaos_privacy_cleanup();
    assert(result == OAOS_SUCCESS);
    
    printf("Privacy initialization test passed\n");
}

void test_permission_management(void)
{
    printf("Testing permission management...\n");
    
    // Initialize system
    oaos_result_t result = oaos_privacy_init();
    assert(result == OAOS_SUCCESS);
    
    // Check initial permission state (should be denied)
    oaos_permission_state_t state;
    result = oaos_privacy_check_permission(&test_app, OAOS_PERMISSION_CAMERA, &state);
    assert(result == OAOS_SUCCESS);
    assert(state == OAOS_PERMISSION_DENIED);
    
    // Grant permission
    result = oaos_privacy_grant_permission(&test_app, OAOS_PERMISSION_CAMERA, 
                                          OAOS_PERMISSION_GRANTED);
    assert(result == OAOS_SUCCESS);
    
    // Check permission is now granted
    result = oaos_privacy_check_permission(&test_app, OAOS_PERMISSION_CAMERA, &state);
    assert(result == OAOS_SUCCESS);
    assert(state == OAOS_PERMISSION_GRANTED);
    
    // Revoke permission
    result = oaos_privacy_revoke_permission(&test_app, OAOS_PERMISSION_CAMERA);
    assert(result == OAOS_SUCCESS);
    
    // Check permission is denied again
    result = oaos_privacy_check_permission(&test_app, OAOS_PERMISSION_CAMERA, &state);
    assert(result == OAOS_SUCCESS);
    assert(state == OAOS_PERMISSION_DENIED);
    
    oaos_privacy_cleanup();
    printf("Permission management test passed\n");
}

void test_permission_request(void)
{
    printf("Testing permission request...\n");
    
    // Initialize system
    oaos_result_t result = oaos_privacy_init();
    assert(result == OAOS_SUCCESS);
    
    // Create permission request
    oaos_permission_request_t request = {
        .app_id = test_app,
        .permission = OAOS_PERMISSION_LOCATION,
        .reason = "Need location for weather updates",
        .required = false,
        .timestamp = time(NULL)
    };
    
    // Request permission
    oaos_permission_state_t granted_state;
    result = oaos_privacy_request_permission(&request, &granted_state);
    assert(result == OAOS_SUCCESS);
    
    // Should be granted once for sensitive permissions
    assert(granted_state == OAOS_PERMISSION_GRANTED_ONCE);
    
    // Check that permission is recorded
    oaos_permission_state_t state;
    result = oaos_privacy_check_permission(&test_app, OAOS_PERMISSION_LOCATION, &state);
    assert(result == OAOS_SUCCESS);
    assert(state == OAOS_PERMISSION_GRANTED_ONCE);
    
    oaos_privacy_cleanup();
    printf("Permission request test passed\n");
}

void test_data_access_logging(void)
{
    printf("Testing data access logging...\n");
    
    // Initialize system
    oaos_result_t result = oaos_privacy_init();
    assert(result == OAOS_SUCCESS);
    
    // Log data access event
    oaos_data_access_event_t event = {
        .app_id = test_app,
        .permission = OAOS_PERMISSION_CONTACTS,
        .access_type = OAOS_DATA_ACCESS_READ,
        .data_description = "Read contact list",
        .data_size = 1024,
        .timestamp = time(NULL),
        .allowed = true
    };
    
    result = oaos_privacy_log_data_access(&event);
    assert(result == OAOS_SUCCESS);
    
    // Get access history
    oaos_data_access_event_t* events;
    size_t count;
    result = oaos_privacy_get_access_history(&test_app, &events, &count);
    assert(result == OAOS_SUCCESS);
    assert(count >= 1);
    
    // Verify the logged event
    bool found = false;
    for (size_t i = 0; i < count; i++) {
        if (events[i].permission == OAOS_PERMISSION_CONTACTS &&
            events[i].access_type == OAOS_DATA_ACCESS_READ &&
            events[i].allowed == true) {
            found = true;
            break;
        }
    }
    assert(found);
    
    // Cleanup events
    for (size_t i = 0; i < count; i++) {
        if (events[i].data_description) {
            free((void*)events[i].data_description);
        }
    }
    free(events);
    
    oaos_privacy_cleanup();
    printf("Data access logging test passed\n");
}

void test_privacy_settings(void)
{
    printf("Testing privacy settings...\n");
    
    // Initialize system
    oaos_result_t result = oaos_privacy_init();
    assert(result == OAOS_SUCCESS);
    
    // Get default settings
    oaos_privacy_settings_t settings;
    result = oaos_privacy_get_settings(&settings);
    assert(result == OAOS_SUCCESS);
    
    // Verify defaults
    assert(settings.analytics_enabled == false);
    assert(settings.crash_reporting_enabled == true);
    assert(settings.require_explicit_consent == true);
    
    // Modify settings
    settings.analytics_enabled = true;
    settings.data_retention_days = 30;
    
    result = oaos_privacy_set_settings(&settings);
    assert(result == OAOS_SUCCESS);
    
    // Verify settings were saved
    oaos_privacy_settings_t saved_settings;
    result = oaos_privacy_get_settings(&saved_settings);
    assert(result == OAOS_SUCCESS);
    assert(saved_settings.analytics_enabled == true);
    assert(saved_settings.data_retention_days == 30);
    
    oaos_privacy_cleanup();
    printf("Privacy settings test passed\n");
}

void test_dashboard_data(void)
{
    printf("Testing privacy dashboard data...\n");
    
    // Initialize system
    oaos_result_t result = oaos_privacy_init();
    assert(result == OAOS_SUCCESS);
    
    // Add some test data
    result = oaos_privacy_grant_permission(&test_app, OAOS_PERMISSION_CAMERA, 
                                          OAOS_PERMISSION_GRANTED);
    assert(result == OAOS_SUCCESS);
    
    oaos_data_access_event_t event = {
        .app_id = test_app,
        .permission = OAOS_PERMISSION_CAMERA,
        .access_type = OAOS_DATA_ACCESS_READ,
        .data_description = "Camera access",
        .data_size = 0,
        .timestamp = time(NULL),
        .allowed = true
    };
    
    result = oaos_privacy_log_data_access(&event);
    assert(result == OAOS_SUCCESS);
    
    // Get dashboard data
    oaos_privacy_dashboard_t dashboard;
    result = oaos_privacy_get_dashboard_data(&dashboard);
    assert(result == OAOS_SUCCESS);
    
    // Verify dashboard contains our test data
    assert(dashboard.total_apps >= 1);
    assert(dashboard.apps_with_permissions >= 1);
    
    oaos_privacy_cleanup();
    printf("Dashboard data test passed\n");
}

void test_utility_functions(void)
{
    printf("Testing utility functions...\n");
    
    // Test permission to string conversion
    const char* camera_str = oaos_privacy_permission_to_string(OAOS_PERMISSION_CAMERA);
    assert(strcmp(camera_str, "Camera") == 0);
    
    const char* unknown_str = oaos_privacy_permission_to_string(999);
    assert(strcmp(unknown_str, "Unknown") == 0);
    
    // Test state to string conversion
    const char* granted_str = oaos_privacy_state_to_string(OAOS_PERMISSION_GRANTED);
    assert(strcmp(granted_str, "Granted") == 0);
    
    const char* denied_str = oaos_privacy_state_to_string(OAOS_PERMISSION_DENIED);
    assert(strcmp(denied_str, "Denied") == 0);
    
    printf("Utility functions test passed\n");
}

int main(void)
{
    printf("Running privacy system tests...\n\n");
    
    // Skip database tests if we can't write to /data
    if (access("/data", W_OK) != 0) {
        printf("Skipping database tests (no write access to /data)\n");
        test_utility_functions();
        printf("\nUtility tests completed!\n");
        return 0;
    }
    
    test_privacy_initialization();
    test_permission_management();
    test_permission_request();
    test_data_access_logging();
    test_privacy_settings();
    test_dashboard_data();
    test_utility_functions();
    
    printf("\nAll privacy system tests passed!\n");
    return 0;
}