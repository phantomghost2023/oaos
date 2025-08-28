#include "oaos/microg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>

void print_usage(const char* program_name) {
    printf("Usage: %s [OPTIONS]\n", program_name);
    printf("Check microG services status and configuration\n\n");
    printf("Options:\n");
    printf("  -h, --help           Show this help message\n");
    printf("  -v, --verbose        Show detailed information\n");
    printf("  -l, --location       Show location services status\n");
    printf("  -p, --push           Show push notification status\n");
    printf("  -a, --accounts       Show account management status\n");
    printf("  -g, --gms            Show Google Play Services compatibility\n");
    printf("  --enable-location    Enable location services\n");
    printf("  --disable-location   Disable location services\n");
}

void print_basic_status(void) {
    printf("microG Services Status\n");
    printf("=====================\n\n");
    
    printf("Service Status: %s\n", oaos_microg_is_available() ? "Running" : "Not running");
    printf("Location Services: %s\n", oaos_location_is_enabled() ? "Enabled" : "Disabled");
    printf("Google Play Services: %s (v%d)\n", 
           oaos_gms_is_available() ? "Compatible" : "Not available",
           oaos_gms_get_version());
    printf("\n");
}

void print_location_status(bool verbose) {
    printf("Location Services\n");
    printf("================\n");
    
    printf("Status: %s\n", oaos_location_is_enabled() ? "Enabled" : "Disabled");
    
    oaos_location_t location;
    int result = oaos_location_get_last_known(&location);
    
    if (result == OAOS_MICROG_SUCCESS) {
        printf("Last Known Location:\n");
        printf("  Latitude: %.6f\n", location.latitude);
        printf("  Longitude: %.6f\n", location.longitude);
        printf("  Altitude: %.2f m\n", location.altitude);
        printf("  Accuracy: %.2f m\n", location.accuracy);
        printf("  Timestamp: %ld\n", location.timestamp);
        
        if (verbose) {
            // Calculate age of location
            time_t now = time(NULL);
            time_t location_time = location.timestamp / 1000;
            int age_seconds = (int)(now - location_time);
            
            printf("  Age: %d seconds\n", age_seconds);
            
            if (age_seconds < 60) {
                printf("  Freshness: Very recent\n");
            } else if (age_seconds < 300) {
                printf("  Freshness: Recent\n");
            } else if (age_seconds < 3600) {
                printf("  Freshness: Somewhat old\n");
            } else {
                printf("  Freshness: Old\n");
            }
        }
    } else {
        printf("Last Known Location: Not available\n");
    }
    
    printf("\n");
}

void print_push_status(bool verbose) {
    printf("Push Notifications\n");
    printf("=================\n");
    
    printf("Service: Available\n");
    
    if (verbose) {
        printf("Supported Features:\n");
        printf("  - App registration\n");
        printf("  - Token management\n");
        printf("  - Message delivery\n");
        printf("  - Upstream messaging\n");
        printf("Protocol: Open push protocol (no Google dependencies)\n");
    }
    
    printf("\n");
}

void print_accounts_status(bool verbose) {
    printf("Account Management\n");
    printf("=================\n");
    
    oaos_account_t* accounts = NULL;
    int count = 0;
    int result = oaos_account_list(&accounts, &count);
    
    if (result == OAOS_MICROG_SUCCESS) {
        printf("Registered Accounts: %d\n", count);
        
        if (verbose && count > 0) {
            printf("\nAccount Details:\n");
            for (int i = 0; i < count; i++) {
                printf("  %d. %s\n", i + 1, accounts[i].account_name);
                printf("     Type: %s\n", accounts[i].account_type);
                printf("     Status: %s\n", 
                       accounts[i].is_authenticated ? "Authenticated" : "Not authenticated");
                
                if (accounts[i].is_authenticated) {
                    printf("     Token: %s...\n", 
                           strlen(accounts[i].auth_token) > 20 ? 
                           strndup(accounts[i].auth_token, 20) : accounts[i].auth_token);
                }
                printf("\n");
            }
        }
        
        // Free account list
        for (int i = 0; i < count; i++) {
            free(accounts[i].account_name);
            free(accounts[i].account_type);
            free(accounts[i].auth_token);
        }
        free(accounts);
    } else {
        printf("Failed to retrieve account information\n");
    }
    
    printf("\n");
}

void print_gms_status(bool verbose) {
    printf("Google Play Services Compatibility\n");
    printf("=================================\n");
    
    printf("Status: %s\n", oaos_gms_is_available() ? "Available" : "Not available");
    printf("Version: %d\n", oaos_gms_get_version());
    printf("Package: %s\n", oaos_gms_get_package_name());
    
    if (verbose) {
        printf("\nSupported APIs:\n");
        printf("  - Location Services API\n");
        printf("  - Google Cloud Messaging (GCM)\n");
        printf("  - Firebase Cloud Messaging (FCM)\n");
        printf("  - Account Management API\n");
        printf("  - Auth API\n");
        printf("  - Maps API (basic)\n");
        
        printf("\nCompatibility Notes:\n");
        printf("  - Provides open-source alternatives to Google services\n");
        printf("  - No data sent to Google servers\n");
        printf("  - Privacy-focused implementation\n");
        printf("  - May have limited functionality compared to official GMS\n");
    }
    
    printf("\n");
}

int main(int argc, char* argv[]) {
    bool verbose = false;
    bool show_location = false;
    bool show_push = false;
    bool show_accounts = false;
    bool show_gms = false;
    bool enable_location = false;
    bool disable_location = false;
    
    static struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {"verbose", no_argument, 0, 'v'},
        {"location", no_argument, 0, 'l'},
        {"push", no_argument, 0, 'p'},
        {"accounts", no_argument, 0, 'a'},
        {"gms", no_argument, 0, 'g'},
        {"enable-location", no_argument, 0, 1001},
        {"disable-location", no_argument, 0, 1002},
        {0, 0, 0, 0}
    };
    
    int c;
    while ((c = getopt_long(argc, argv, "hvlpag", long_options, NULL)) != -1) {
        switch (c) {
            case 'h':
                print_usage(argv[0]);
                return 0;
            case 'v':
                verbose = true;
                break;
            case 'l':
                show_location = true;
                break;
            case 'p':
                show_push = true;
                break;
            case 'a':
                show_accounts = true;
                break;
            case 'g':
                show_gms = true;
                break;
            case 1001:
                enable_location = true;
                break;
            case 1002:
                disable_location = true;
                break;
            case '?':
                print_usage(argv[0]);
                return 1;
            default:
                break;
        }
    }
    
    // Initialize microG
    int result = oaos_microg_init();
    if (result != OAOS_MICROG_SUCCESS) {
        printf("Error: Failed to initialize microG services (%d)\n", result);
        printf("Make sure the microG service is running.\n");
        return 1;
    }
    
    // Handle location enable/disable
    if (enable_location) {
        oaos_location_set_enabled(true);
        printf("Location services enabled\n");
    }
    
    if (disable_location) {
        oaos_location_set_enabled(false);
        printf("Location services disabled\n");
    }
    
    // If no specific sections requested, show basic status
    if (!show_location && !show_push && !show_accounts && !show_gms) {
        print_basic_status();
    }
    
    // Show requested sections
    if (show_location) {
        print_location_status(verbose);
    }
    
    if (show_push) {
        print_push_status(verbose);
    }
    
    if (show_accounts) {
        print_accounts_status(verbose);
    }
    
    if (show_gms) {
        print_gms_status(verbose);
    }
    
    // Cleanup
    oaos_microg_cleanup();
    
    return 0;
}