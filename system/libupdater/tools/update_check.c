/*
 * Open Android OS Update Check Tool
 * 
 * Command-line tool for checking available system updates
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <time.h>

#include "oaos/update.h"

static void print_usage(const char* program_name) {
    printf("Usage: %s [OPTIONS]\n", program_name);
    printf("\nOptions:\n");
    printf("  -h, --help          Show this help message\n");
    printf("  -f, --force         Force check even if recently checked\n");
    printf("  -c, --channel CHAN  Check specific update channel (stable, beta, dev)\n");
    printf("  -j, --json          Output results in JSON format\n");
    printf("  -q, --quiet         Quiet mode (only show available updates)\n");
    printf("  -v, --verbose       Verbose output with detailed information\n");
    printf("\nExamples:\n");
    printf("  %s                  Check for updates on stable channel\n", program_name);
    printf("  %s --force --json   Force check and output JSON\n", program_name);
    printf("  %s --channel beta   Check beta channel updates\n", program_name);
}

static void print_update_json(const oaos_update_package_t* updates, int count) {
    printf("{\n");
    printf("  \"updates_available\": %d,\n", count);
    printf("  \"updates\": [\n");
    
    for (int i = 0; i < count; i++) {
        printf("    {\n");
        printf("      \"package_id\": \"%s\",\n", updates[i].package_id);
        printf("      \"version\": \"%s\",\n", updates[i].version);
        printf("      \"description\": \"%s\",\n", updates[i].description);
        printf("      \"type\": \"%s\",\n", oaos_update_type_to_string(updates[i].type));
        printf("      \"priority\": \"%s\",\n", oaos_update_priority_to_string(updates[i].priority));
        printf("      \"size_bytes\": %lu,\n", updates[i].size_bytes);
        printf("      \"requires_reboot\": %s,\n", updates[i].requires_reboot ? "true" : "false");
        printf("      \"is_delta_update\": %s,\n", updates[i].is_delta_update ? "true" : "false");
        printf("      \"release_date\": %ld\n", updates[i].release_date);
        printf("    }%s\n", (i < count - 1) ? "," : "");
    }
    
    printf("  ]\n");
    printf("}\n");
}

static void print_update_human(const oaos_update_package_t* updates, int count, int verbose) {
    if (count == 0) {
        printf("No updates available.\n");
        return;
    }
    
    printf("Found %d available update%s:\n\n", count, (count == 1) ? "" : "s");
    
    for (int i = 0; i < count; i++) {
        const oaos_update_package_t* update = &updates[i];
        
        // Priority indicator
        const char* priority_icon;
        switch (update->priority) {
            case OAOS_UPDATE_PRIORITY_CRITICAL: priority_icon = "🚨"; break;
            case OAOS_UPDATE_PRIORITY_HIGH: priority_icon = "⚠️"; break;
            case OAOS_UPDATE_PRIORITY_NORMAL: priority_icon = "ℹ️"; break;
            case OAOS_UPDATE_PRIORITY_LOW: priority_icon = "💡"; break;
            default: priority_icon = "❓"; break;
        }
        
        printf("%s %s Update: %s\n", priority_icon,
               oaos_update_type_to_string(update->type), update->version);
        printf("   Package: %s\n", update->package_id);
        printf("   Priority: %s\n", oaos_update_priority_to_string(update->priority));
        
        // Format size
        char size_str[64];
        oaos_update_format_bytes(update->size_bytes, size_str, sizeof(size_str));
        printf("   Size: %s", size_str);
        
        if (update->is_delta_update) {
            printf(" (Delta update)");
        }
        printf("\n");
        
        printf("   Reboot required: %s\n", update->requires_reboot ? "Yes" : "No");
        printf("   Description: %s\n", update->description);
        
        if (verbose) {
            printf("   Release date: %s", ctime(&update->release_date));
            if (update->is_delta_update) {
                printf("   Base version: %s\n", update->base_version);
            }
            printf("   Download URL: %s\n", update->download_url);
            
            if (strlen(update->changelog) > 0) {
                printf("   Changelog:\n");
                // Print changelog with indentation
                char* changelog = strdup(update->changelog);
                char* line = strtok(changelog, "\n");
                while (line) {
                    printf("     %s\n", line);
                    line = strtok(NULL, "\n");
                }
                free(changelog);
            }
        }
        
        printf("\n");
    }
}

int main(int argc, char* argv[]) {
    int force_check = 0;
    int json_output = 0;
    int quiet = 0;
    int verbose = 0;
    char channel[32] = "stable";
    
    // Parse command line options
    static struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {"force", no_argument, 0, 'f'},
        {"channel", required_argument, 0, 'c'},
        {"json", no_argument, 0, 'j'},
        {"quiet", no_argument, 0, 'q'},
        {"verbose", no_argument, 0, 'v'},
        {0, 0, 0, 0}
    };
    
    int c;
    while ((c = getopt_long(argc, argv, "hfc:jqv", long_options, NULL)) != -1) {
        switch (c) {
            case 'h':
                print_usage(argv[0]);
                return 0;
            case 'f':
                force_check = 1;
                break;
            case 'c':
                strncpy(channel, optarg, sizeof(channel) - 1);
                break;
            case 'j':
                json_output = 1;
                break;
            case 'q':
                quiet = 1;
                break;
            case 'v':
                verbose = 1;
                break;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }
    
    if (!quiet && !json_output) {
        printf("Open Android OS Update Checker\n");
        printf("Checking for updates on '%s' channel...\n\n", channel);
    }
    
    // Initialize update manager
    if (oaos_update_init() != 0) {
        if (!json_output) {
            fprintf(stderr, "Error: Failed to connect to Update Manager\n");
            fprintf(stderr, "Make sure the update_manager service is running\n");
        } else {
            printf("{\"error\": \"Failed to connect to Update Manager\"}\n");
        }
        return 1;
    }
    
    // Check for updates
    oaos_update_package_t updates[10];
    int update_count = oaos_update_check_updates(updates, 10, force_check);
    
    if (update_count < 0) {
        if (!json_output) {
            fprintf(stderr, "Error: Failed to check for updates (code: %d)\n", update_count);
        } else {
            printf("{\"error\": \"Failed to check for updates\", \"error_code\": %d}\n", update_count);
        }
        oaos_update_cleanup();
        return 1;
    }
    
    // Output results
    if (json_output) {
        print_update_json(updates, update_count);
    } else {
        print_update_human(updates, update_count, verbose);
        
        if (!quiet && update_count > 0) {
            printf("To download and install updates, use:\n");
            printf("  update_install <package_id>\n");
            printf("\nTo create a system snapshot before updating:\n");
            printf("  snapshot_manager --create \"Pre-update snapshot\"\n");
        }
    }
    
    // Cleanup
    oaos_update_cleanup();
    
    // Return appropriate exit code
    return (update_count > 0) ? 0 : 2;  // 0 = updates available, 2 = no updates
}