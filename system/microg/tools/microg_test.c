#include "oaos/microg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>

static bool g_running = true;
static int g_location_updates = 0;
static int g_push_messages = 0;

void signal_handler(int sig) {
    (void)sig;
    g_running = false;
    printf("\nShutting down microG test...\n");
}

void location_callback(const oaos_location_t* location, void* user_data) {
    (void)user_data;
    g_location_updates++;
    printf("Location Update #%d:\n", g_location_updates);
    printf("  Latitude: %.6f\n", location->latitude);
    printf("  Longitude: %.6f\n", location->longitude);
    printf("  Altitude: %.2f m\n", location->altitude);
    printf("  Accuracy: %.2f m\n", location->accuracy);
    printf("  Timestamp: %ld\n", location->timestamp);
    printf("\n");
}

void push_callback(const oaos_push_message_t* message, void* user_data) {
    (void)user_data;
    g_push_messages++;
    printf("Push Message #%d:\n", g_push_messages);
    printf("  Title: %s\n", message->title ? message->title : "N/A");
    printf("  Body: %s\n", message->body ? message->body : "N/A");
    printf("  Data: %s\n", message->data ? message->data : "N/A");
    printf("  Priority: %d\n", message->priority);
    printf("  Timestamp: %ld\n", message->timestamp);
    printf("\n");
}

void test_location_services(void) {
    printf("=== Testing Location Services ===\n");
    
    // Check if location is enabled
    if (oaos_location_is_enabled()) {
        printf("Location services are enabled\n");
    } else {
        printf("Location services are disabled, enabling...\n");
        oaos_location_set_enabled(true);
    }
    
    // Get last known location
    oaos_location_t last_location;
    if (oaos_location_get_last_known(&last_location) == OAOS_MICROG_SUCCESS) {
        printf("Last known location:\n");
        printf("  Latitude: %.6f\n", last_location.latitude);
        printf("  Longitude: %.6f\n", last_location.longitude);
        printf("  Accuracy: %.2f m\n", last_location.accuracy);
    } else {
        printf("No last known location available\n");
    }
    
    // Request location updates
    oaos_location_request_t request = {
        .priority = 1,
        .interval = 5000,        // 5 seconds
        .fastest_interval = 2000, // 2 seconds
        .smallest_displacement = 5.0f
    };
    
    int result = oaos_location_request_updates(&request, location_callback, NULL);
    if (result == OAOS_MICROG_SUCCESS) {
        printf("Successfully registered for location updates\n");
    } else {
        printf("Failed to register for location updates: %d\n", result);
    }
    
    printf("\n");
}

void test_push_notifications(void) {
    printf("=== Testing Push Notifications ===\n");
    
    // Register for push notifications
    const char* app_id = "com.example.testapp";
    const char* sender_id = "123456789";
    
    oaos_push_registration_t* registration = NULL;
    int result = oaos_push_register(app_id, sender_id, &registration);
    
    if (result == OAOS_MICROG_SUCCESS && registration) {
        printf("Push registration successful:\n");
        printf("  App ID: %s\n", registration->app_id);
        printf("  Sender ID: %s\n", registration->sender_id);
        printf("  Token: %s\n", registration->token);
        
        // Free registration
        free(registration->token);
        free(registration->app_id);
        free(registration->sender_id);
        free(registration);
    } else {
        printf("Push registration failed: %d\n", result);
    }
    
    // Set push callback
    result = oaos_push_set_callback(push_callback, NULL);
    if (result == OAOS_MICROG_SUCCESS) {
        printf("Push callback registered successfully\n");
    } else {
        printf("Failed to register push callback: %d\n", result);
    }
    
    printf("\n");
}

void test_account_management(void) {
    printf("=== Testing Account Management ===\n");
    
    // Add test account
    const char* account_name = "test@example.com";
    const char* account_type = "com.google";
    const char* password = "testpassword";
    
    int result = oaos_account_add(account_name, account_type, password);
    if (result == OAOS_MICROG_SUCCESS) {
        printf("Account added successfully: %s\n", account_name);
    } else {
        printf("Failed to add account: %d\n", result);
    }
    
    // List accounts
    oaos_account_t* accounts = NULL;
    int count = 0;
    result = oaos_account_list(&accounts, &count);
    
    if (result == OAOS_MICROG_SUCCESS) {
        printf("Found %d accounts:\n", count);
        for (int i = 0; i < count; i++) {
            printf("  %d. %s (%s) - %s\n", i + 1,
                   accounts[i].account_name,
                   accounts[i].account_type,
                   accounts[i].is_authenticated ? "Authenticated" : "Not authenticated");
        }
        
        // Free account list
        for (int i = 0; i < count; i++) {
            free(accounts[i].account_name);
            free(accounts[i].account_type);
            free(accounts[i].auth_token);
        }
        free(accounts);
    } else {
        printf("Failed to list accounts: %d\n", result);
    }
    
    // Get auth token
    oaos_auth_request_t auth_request = {
        .scope = "https://www.googleapis.com/auth/userinfo.email",
        .auth_token_type = "oauth2",
        .invalidate_cache = false
    };
    
    char* auth_token = NULL;
    result = oaos_account_get_auth_token(account_name, &auth_request, &auth_token);
    
    if (result == OAOS_MICROG_SUCCESS && auth_token) {
        printf("Auth token retrieved: %s\n", auth_token);
        free(auth_token);
    } else {
        printf("Failed to get auth token: %d\n", result);
    }
    
    printf("\n");
}

void test_gms_compatibility(void) {
    printf("=== Testing Google Play Services Compatibility ===\n");
    
    if (oaos_gms_is_available()) {
        printf("Google Play Services compatibility: Available\n");
        printf("Version: %d\n", oaos_gms_get_version());
        printf("Package name: %s\n", oaos_gms_get_package_name());
    } else {
        printf("Google Play Services compatibility: Not available\n");
    }
    
    printf("\n");
}

void print_status(void) {
    printf("=== microG Test Status ===\n");
    printf("Location updates received: %d\n", g_location_updates);
    printf("Push messages received: %d\n", g_push_messages);
    printf("microG available: %s\n", oaos_microg_is_available() ? "Yes" : "No");
    printf("\n");
}

int main(int argc, char* argv[]) {
    printf("microG Services Test Application\n");
    printf("================================\n\n");
    
    // Set up signal handler
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    // Initialize microG
    printf("Initializing microG services...\n");
    int result = oaos_microg_init();
    if (result != OAOS_MICROG_SUCCESS) {
        printf("Failed to initialize microG: %d\n", result);
        return 1;
    }
    printf("microG initialized successfully\n\n");
    
    // Run tests
    test_location_services();
    test_push_notifications();
    test_account_management();
    test_gms_compatibility();
    
    // Main loop
    printf("Running test loop (Ctrl+C to exit)...\n");
    int status_counter = 0;
    
    while (g_running) {
        sleep(1);
        status_counter++;
        
        // Print status every 10 seconds
        if (status_counter % 10 == 0) {
            print_status();
        }
    }
    
    // Cleanup
    printf("Cleaning up microG services...\n");
    oaos_microg_cleanup();
    
    printf("Test completed. Final statistics:\n");
    printf("- Location updates: %d\n", g_location_updates);
    printf("- Push messages: %d\n", g_push_messages);
    
    return 0;
}