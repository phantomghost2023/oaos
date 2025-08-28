/*
 * Open Android OS Security Status Tool
 * 
 * Command-line tool for checking security manager status and recent events
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <time.h>

#include "oaos/security.h"

static void print_usage(const char* program_name) {
    printf("Usage: %s [OPTIONS]\n", program_name);
    printf("\nOptions:\n");
    printf("  -h, --help          Show this help message\n");
    printf("  -s, --status        Show security manager status\n");
    printf("  -e, --events        Show recent security events\n");
    printf("  -a, --all           Show both status and events\n");
    printf("  -j, --json          Output in JSON format\n");
    printf("  -n, --count N       Number of events to show (default: 10)\n");
    printf("  -l, --level LEVEL   Minimum event severity (info, warning, error, critical)\n");
    printf("\nExamples:\n");
    printf("  %s --status\n", program_name);
    printf("  %s --events --count 20\n", program_name);
    printf("  %s --all --json\n", program_name);
}

static oaos_security_level_t parse_security_level(const char* level_str) {
    if (strcasecmp(level_str, "info") == 0) {
        return OAOS_SECURITY_LEVEL_INFO;
    } else if (strcasecmp(level_str, "warning") == 0) {
        return OAOS_SECURITY_LEVEL_WARNING;
    } else if (strcasecmp(level_str, "error") == 0) {
        return OAOS_SECURITY_LEVEL_ERROR;
    } else if (strcasecmp(level_str, "critical") == 0) {
        return OAOS_SECURITY_LEVEL_CRITICAL;
    }
    return OAOS_SECURITY_LEVEL_INFO;  // Default
}

static void print_status_json(const oaos_security_context_t* status) {
    printf("{\n");
    printf("  \"initialized\": %s,\n", status->initialized ? "true" : "false");
    printf("  \"malware_db_loaded\": %s,\n", status->malware_db_loaded ? "true" : "false");
    printf("  \"selinux_enabled\": %s,\n", status->selinux_enabled ? "true" : "false");
    printf("  \"vpn_active\": %s,\n", status->vpn_active ? "true" : "false");
    printf("  \"secure_dns_enabled\": %s,\n", status->secure_dns_enabled ? "true" : "false");
    printf("  \"last_integrity_check\": %ld,\n", status->last_integrity_check);
    printf("  \"active_sandboxes\": %u,\n", status->active_sandboxes);
    printf("  \"total_scans\": %u,\n", status->total_scans);
    printf("  \"malware_detected\": %u\n", status->malware_detected);
    printf("}\n");
}

static void print_status_human(const oaos_security_context_t* status) {
    printf("Security Manager Status\n");
    printf("======================\n");
    printf("Initialized: %s\n", status->initialized ? "✅ Yes" : "❌ No");
    printf("Malware DB Loaded: %s\n", status->malware_db_loaded ? "✅ Yes" : "❌ No");
    printf("SELinux Enabled: %s\n", status->selinux_enabled ? "✅ Yes" : "❌ No");
    printf("VPN Active: %s\n", status->vpn_active ? "✅ Yes" : "❌ No");
    printf("Secure DNS: %s\n", status->secure_dns_enabled ? "✅ Yes" : "❌ No");
    
    if (status->last_integrity_check > 0) {
        printf("Last Integrity Check: %s", ctime(&status->last_integrity_check));
    } else {
        printf("Last Integrity Check: Never\n");
    }
    
    printf("\nStatistics:\n");
    printf("Active Sandboxes: %u\n", status->active_sandboxes);
    printf("Total Scans: %u\n", status->total_scans);
    printf("Malware Detected: %u\n", status->malware_detected);
    printf("\n");
}

static void print_events_json(const oaos_security_event_t* events, int count) {
    printf("{\n");
    printf("  \"event_count\": %d,\n", count);
    printf("  \"events\": [\n");
    
    for (int i = 0; i < count; i++) {
        printf("    {\n");
        printf("      \"timestamp\": %ld,\n", events[i].timestamp);
        printf("      \"type\": \"%s\",\n", 
               oaos_security_event_type_to_string(events[i].type));
        printf("      \"severity\": \"%s\",\n", 
               oaos_security_level_to_string(events[i].severity));
        printf("      \"source\": \"%s\",\n", events[i].source);
        printf("      \"description\": \"%s\"\n", events[i].description);
        printf("    }%s\n", (i < count - 1) ? "," : "");
    }
    
    printf("  ]\n");
    printf("}\n");
}

static void print_events_human(const oaos_security_event_t* events, int count) {
    printf("Recent Security Events\n");
    printf("=====================\n");
    
    if (count == 0) {
        printf("No events found.\n\n");
        return;
    }
    
    for (int i = 0; i < count; i++) {
        const char* severity_icon;
        switch (events[i].severity) {
            case OAOS_SECURITY_LEVEL_INFO: severity_icon = "ℹ️"; break;
            case OAOS_SECURITY_LEVEL_WARNING: severity_icon = "⚠️"; break;
            case OAOS_SECURITY_LEVEL_ERROR: severity_icon = "❌"; break;
            case OAOS_SECURITY_LEVEL_CRITICAL: severity_icon = "🚨"; break;
            default: severity_icon = "❓"; break;
        }
        
        printf("%s [%s] %s\n", severity_icon,
               oaos_security_level_to_string(events[i].severity),
               oaos_security_event_type_to_string(events[i].type));
        printf("   Time: %s", ctime(&events[i].timestamp));
        printf("   Source: %s\n", events[i].source);
        printf("   Description: %s\n", events[i].description);
        printf("\n");
    }
}

int main(int argc, char* argv[]) {
    int show_status = 0;
    int show_events = 0;
    int json_output = 0;
    int event_count = 10;
    oaos_security_level_t min_severity = OAOS_SECURITY_LEVEL_INFO;
    
    // Parse command line options
    static struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {"status", no_argument, 0, 's'},
        {"events", no_argument, 0, 'e'},
        {"all", no_argument, 0, 'a'},
        {"json", no_argument, 0, 'j'},
        {"count", required_argument, 0, 'n'},
        {"level", required_argument, 0, 'l'},
        {0, 0, 0, 0}
    };
    
    int c;
    while ((c = getopt_long(argc, argv, "hseajn:l:", long_options, NULL)) != -1) {
        switch (c) {
            case 'h':
                print_usage(argv[0]);
                return 0;
            case 's':
                show_status = 1;
                break;
            case 'e':
                show_events = 1;
                break;
            case 'a':
                show_status = 1;
                show_events = 1;
                break;
            case 'j':
                json_output = 1;
                break;
            case 'n':
                event_count = atoi(optarg);
                if (event_count <= 0 || event_count > 100) {
                    fprintf(stderr, "Error: Event count must be between 1 and 100\n");
                    return 1;
                }
                break;
            case 'l':
                min_severity = parse_security_level(optarg);
                break;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }
    
    // Default to showing status if no options specified
    if (!show_status && !show_events) {
        show_status = 1;
    }
    
    // Initialize security manager
    if (oaos_security_init() != 0) {
        if (!json_output) {
            fprintf(stderr, "Error: Failed to connect to Security Manager\n");
            fprintf(stderr, "Make sure the security_manager service is running\n");
        } else {
            printf("{\"error\": \"Failed to connect to Security Manager\"}\n");
        }
        return 1;
    }
    
    int exit_code = 0;
    
    if (json_output) {
        printf("{\n");
    }
    
    // Show status
    if (show_status) {
        oaos_security_context_t status;
        if (oaos_security_get_status(&status) == 0) {
            if (json_output) {
                printf("  \"status\": ");
                print_status_json(&status);
                if (show_events) printf(",\n");
            } else {
                print_status_human(&status);
            }
        } else {
            if (!json_output) {
                fprintf(stderr, "Error: Failed to get security status\n");
            }
            exit_code = 1;
        }
    }
    
    // Show events
    if (show_events) {
        oaos_security_event_t events[100];
        int received_count = oaos_security_get_events(events, event_count, min_severity);
        
        if (received_count >= 0) {
            if (json_output) {
                printf("  \"events\": ");
                print_events_json(events, received_count);
            } else {
                print_events_human(events, received_count);
            }
        } else {
            if (!json_output) {
                fprintf(stderr, "Error: Failed to get security events\n");
            }
            exit_code = 1;
        }
    }
    
    if (json_output) {
        printf("}\n");
    }
    
    // Cleanup
    oaos_security_cleanup();
    
    return exit_code;
}