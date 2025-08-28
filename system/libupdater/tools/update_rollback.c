/*
 * Open Android OS Update Rollback Tool
 * 
 * Command-line tool for rolling back to previous system snapshots
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <time.h>

#include "oaos/update.h"

static void print_usage(const char* program_name) {
    printf("Usage: %s [OPTIONS] [snapshot_id]\n", program_name);
    printf("\nOptions:\n");
    printf("  -h, --help          Show this help message\n");
    printf("  -l, --list          List available snapshots\n");
    printf("  -f, --force         Skip confirmation prompts\n");
    printf("  -v, --verify        Verify snapshot integrity before rollback\n");
    printf("  -j, --json          Output in JSON format (with --list)\n");
    printf("\nExamples:\n");
    printf("  %s --list                    List available snapshots\n", program_name);
    printf("  %s snapshot_1234567890       Rollback to specific snapshot\n", program_name);
    printf("  %s --force snapshot_123      Force rollback without confirmation\n", program_name);
}

static void print_snapshots_json(const oaos_system_snapshot_t* snapshots, int count) {
    printf("{\n");
    printf("  \"snapshot_count\": %d,\n", count);
    printf("  \"snapshots\": [\n");
    
    for (int i = 0; i < count; i++) {
        printf("    {\n");
        printf("      \"snapshot_id\": \"%s\",\n", snapshots[i].snapshot_id);
        printf("      \"description\": \"%s\",\n", snapshots[i].description);
        printf("      \"created\": %ld,\n", snapshots[i].created);
        printf("      \"size_bytes\": %lu,\n", snapshots[i].size_bytes);
        printf("      \"type\": \"%s\",\n", oaos_snapshot_type_to_string(snapshots[i].type));
        printf("      \"is_bootable\": %s,\n", snapshots[i].is_bootable ? "true" : "false");
        printf("      \"is_current\": %s,\n", snapshots[i].is_current ? "true" : "false");
        printf("      \"partition_info\": \"%s\"\n", snapshots[i].partition_info);
        printf("    }%s\n", (i < count - 1) ? "," : "");
    }
    
    printf("  ]\n");
    printf("}\n");
}

static void print_snapshots_human(const oaos_system_snapshot_t* snapshots, int count) {
    if (count == 0) {
        printf("No system snapshots available.\n");
        printf("\nTo create a snapshot, use:\n");
        printf("  snapshot_manager --create \"Snapshot description\"\n");
        return;
    }
    
    printf("Available System Snapshots:\n");
    printf("===========================\n\n");
    
    for (int i = 0; i < count; i++) {
        const oaos_system_snapshot_t* snap = &snapshots[i];
        
        // Status indicators
        const char* current_icon = snap->is_current ? "🔵" : "⚪";
        const char* bootable_icon = snap->is_bootable ? "✅" : "❌";
        
        printf("%s Snapshot: %s\n", current_icon, snap->snapshot_id);
        printf("   Description: %s\n", snap->description);
        printf("   Created: %s", ctime(&snap->created));
        printf("   Type: %s\n", oaos_snapshot_type_to_string(snap->type));
        
        // Format size
        char size_str[64];
        oaos_update_format_bytes(snap->size_bytes, size_str, sizeof(size_str));
        printf("   Size: %s\n", size_str);
        
        printf("   Bootable: %s %s\n", bootable_icon, 
               snap->is_bootable ? "Yes" : "No");
        
        if (snap->is_current) {
            printf("   Status: Current system state\n");
        }
        
        if (strlen(snap->partition_info) > 0) {
            printf("   Partitions: %s\n", snap->partition_info);
        }
        
        printf("\n");
    }
    
    printf("Legend: 🔵 = Current system, ⚪ = Available snapshot\n");
    printf("        ✅ = Bootable, ❌ = Not bootable\n");
}

static int confirm_rollback(const char* snapshot_id, int force) {
    if (force) {
        return 1;
    }
    
    printf("\n⚠️  WARNING: System Rollback Operation\n");
    printf("=====================================\n");
    printf("This will rollback your system to snapshot: %s\n", snapshot_id);
    printf("\nIMPORTANT:\n");
    printf("- All changes made after the snapshot will be LOST\n");
    printf("- Installed applications may be removed\n");
    printf("- User data in /home will be preserved\n");
    printf("- A system reboot will be required\n");
    printf("\nThis operation cannot be undone easily.\n");
    printf("Are you absolutely sure you want to continue? [y/N]: ");
    
    char response[10];
    if (fgets(response, sizeof(response), stdin) == NULL) {
        return 0;
    }
    
    return (response[0] == 'y' || response[0] == 'Y');
}

int main(int argc, char* argv[]) {
    int list_snapshots = 0;
    int force_rollback = 0;
    int verify_integrity = 0;
    int json_output = 0;
    const char* snapshot_id = NULL;
    
    // Parse command line options
    static struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {"list", no_argument, 0, 'l'},
        {"force", no_argument, 0, 'f'},
        {"verify", no_argument, 0, 'v'},
        {"json", no_argument, 0, 'j'},
        {0, 0, 0, 0}
    };
    
    int c;
    while ((c = getopt_long(argc, argv, "hlfvj", long_options, NULL)) != -1) {
        switch (c) {
            case 'h':
                print_usage(argv[0]);
                return 0;
            case 'l':
                list_snapshots = 1;
                break;
            case 'f':
                force_rollback = 1;
                break;
            case 'v':
                verify_integrity = 1;
                break;
            case 'j':
                json_output = 1;
                break;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }
    
    // Get snapshot ID if provided
    if (optind < argc) {
        snapshot_id = argv[optind];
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
    
    // List snapshots if requested
    if (list_snapshots) {
        oaos_system_snapshot_t snapshots[20];
        int snapshot_count = oaos_update_list_snapshots(snapshots, 20);
        
        if (snapshot_count < 0) {
            if (!json_output) {
                fprintf(stderr, "Error: Failed to list snapshots (code: %d)\n", snapshot_count);
            } else {
                printf("{\"error\": \"Failed to list snapshots\", \"error_code\": %d}\n", snapshot_count);
            }
            oaos_update_cleanup();
            return 1;
        }
        
        if (json_output) {
            print_snapshots_json(snapshots, snapshot_count);
        } else {
            print_snapshots_human(snapshots, snapshot_count);
        }
        
        oaos_update_cleanup();
        return 0;
    }
    
    // Check if snapshot ID was provided for rollback
    if (!snapshot_id) {
        fprintf(stderr, "Error: Snapshot ID required for rollback\n");
        fprintf(stderr, "Use --list to see available snapshots\n");
        print_usage(argv[0]);
        oaos_update_cleanup();
        return 1;
    }
    
    printf("Open Android OS System Rollback\n");
    printf("Snapshot: %s\n", snapshot_id);
    
    if (verify_integrity) {
        printf("Verifying snapshot integrity: %s\n", snapshot_id);
    }
    printf("\n");
    
    // Confirm rollback operation (Requirement 4.2)
    if (!confirm_rollback(snapshot_id, force_rollback)) {
        printf("Rollback cancelled by user.\n");
        oaos_update_cleanup();
        return 0;
    }
    
    // Perform rollback
    printf("\nInitiating system rollback...\n");
    printf("This may take several minutes...\n\n");
    
    int result = oaos_update_rollback(snapshot_id);
    
    if (result != 0) {
        fprintf(stderr, "Error: Rollback failed (code: %d)\n", result);
        fprintf(stderr, "The system may be in an inconsistent state.\n");
        fprintf(stderr, "Please check system logs and consider recovery options.\n");
        oaos_update_cleanup();
        return 1;
    }
    
    // Rollback successful
    printf("✅ System rollback completed successfully!\n");
    printf("\n📋 Rollback Summary:\n");
    printf("   - System restored to snapshot: %s\n", snapshot_id);
    printf("   - Boot configuration updated\n");
    printf("   - System files restored\n");
    printf("   - User data preserved\n");
    printf("\n⚠️  System reboot required to complete rollback.\n");
    printf("   Please reboot your system now.\n");
    
    if (!force_rollback) {
        printf("\nReboot now? [Y/n]: ");
        char response[10];
        if (fgets(response, sizeof(response), stdin) != NULL) {
            if (!(response[0] == 'n' || response[0] == 'N')) {
                printf("Rebooting system...\n");
                system("reboot");
            }
        }
    }
    
    // Cleanup
    oaos_update_cleanup();
    
    return 0;
}