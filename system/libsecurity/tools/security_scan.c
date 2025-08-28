/*
 * Open Android OS Security Scanner Tool
 * 
 * Command-line tool for scanning applications for malware
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <time.h>

#include "oaos/security.h"

static void print_usage(const char* program_name) {
    printf("Usage: %s [OPTIONS] <app_path>\n", program_name);
    printf("\nOptions:\n");
    printf("  -h, --help          Show this help message\n");
    printf("  -v, --verbose       Verbose output\n");
    printf("  -q, --quiet         Quiet mode (only show results)\n");
    printf("  -j, --json          Output results in JSON format\n");
    printf("\nExamples:\n");
    printf("  %s /data/app/com.example.app.apk\n", program_name);
    printf("  %s --json /system/app/Calculator.apk\n", program_name);
}

static void print_scan_result_json(const oaos_scan_result_t* result) {
    printf("{\n");
    printf("  \"app_path\": \"%s\",\n", result->app_path);
    printf("  \"status\": \"%s\",\n", 
           (result->status == OAOS_SCAN_CLEAN) ? "clean" :
           (result->status == OAOS_SCAN_MALWARE_DETECTED) ? "malware" :
           (result->status == OAOS_SCAN_SUSPICIOUS) ? "suspicious" : "error");
    printf("  \"threat_level\": \"%s\",\n", 
           oaos_threat_level_to_string(result->threat_level));
    printf("  \"threat_name\": \"%s\",\n", result->threat_name);
    printf("  \"file_hash\": \"%s\",\n", result->file_hash);
    printf("  \"scan_time\": %ld,\n", result->scan_time);
    printf("  \"scan_duration_ms\": %u\n", result->scan_duration_ms);
    printf("}\n");
}

static void print_scan_result_human(const oaos_scan_result_t* result, int verbose) {
    printf("Scan Results for: %s\n", result->app_path);
    printf("=====================================\n");
    
    switch (result->status) {
        case OAOS_SCAN_CLEAN:
            printf("Status: ✅ CLEAN\n");
            break;
        case OAOS_SCAN_MALWARE_DETECTED:
            printf("Status: ⚠️  MALWARE DETECTED\n");
            printf("Threat: %s (%s)\n", result->threat_name,
                   oaos_threat_level_to_string(result->threat_level));
            break;
        case OAOS_SCAN_SUSPICIOUS:
            printf("Status: ⚠️  SUSPICIOUS\n");
            printf("Threat Level: %s\n", 
                   oaos_threat_level_to_string(result->threat_level));
            break;
        case OAOS_SCAN_ERROR:
            printf("Status: ❌ ERROR\n");
            break;
        default:
            printf("Status: ❓ UNKNOWN\n");
            break;
    }
    
    if (verbose) {
        printf("\nDetailed Information:\n");
        printf("File Hash: %s\n", result->file_hash);
        printf("Scan Time: %s", ctime(&result->scan_time));
        printf("Duration: %u ms\n", result->scan_duration_ms);
    }
    
    printf("\n");
}

int main(int argc, char* argv[]) {
    int verbose = 0;
    int quiet = 0;
    int json_output = 0;
    const char* app_path = NULL;
    
    // Parse command line options
    static struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {"verbose", no_argument, 0, 'v'},
        {"quiet", no_argument, 0, 'q'},
        {"json", no_argument, 0, 'j'},
        {0, 0, 0, 0}
    };
    
    int c;
    while ((c = getopt_long(argc, argv, "hvqj", long_options, NULL)) != -1) {
        switch (c) {
            case 'h':
                print_usage(argv[0]);
                return 0;
            case 'v':
                verbose = 1;
                break;
            case 'q':
                quiet = 1;
                break;
            case 'j':
                json_output = 1;
                break;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }
    
    // Check for required app path argument
    if (optind >= argc) {
        fprintf(stderr, "Error: Application path required\n");
        print_usage(argv[0]);
        return 1;
    }
    
    app_path = argv[optind];
    
    if (!quiet && !json_output) {
        printf("Open Android OS Security Scanner\n");
        printf("Scanning: %s\n\n", app_path);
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
    
    // Perform scan
    oaos_scan_result_t result;
    int scan_result = oaos_security_scan_app(app_path, &result);
    
    if (scan_result != 0) {
        if (!json_output) {
            fprintf(stderr, "Error: Scan failed (code: %d)\n", scan_result);
        } else {
            printf("{\"error\": \"Scan failed\", \"error_code\": %d}\n", scan_result);
        }
        oaos_security_cleanup();
        return 1;
    }
    
    // Output results
    if (json_output) {
        print_scan_result_json(&result);
    } else {
        print_scan_result_human(&result, verbose);
    }
    
    // Cleanup
    oaos_security_cleanup();
    
    // Return appropriate exit code
    switch (result.status) {
        case OAOS_SCAN_CLEAN:
            return 0;
        case OAOS_SCAN_MALWARE_DETECTED:
            return 2;  // Malware detected
        case OAOS_SCAN_SUSPICIOUS:
            return 3;  // Suspicious content
        case OAOS_SCAN_ERROR:
        default:
            return 1;  // Error
    }
}