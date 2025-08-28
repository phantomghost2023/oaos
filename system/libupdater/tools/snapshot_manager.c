/*
 * Open Android OS Snapshot Manager Tool
 * 
 * Command-line tool for managing system snapshots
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
    printf("  -h, --help              Show this help message\n");
    printf("  -c, --create DESC       Create new system snapshot with description\n");
    printf("  -l, --list              List all available snapshots\n");
    printf("  -d, --delete ID         Delete snapshot by ID\n");
    printf("  -t, --type TYPE         Snapshot type (full, incremental, boot, data)\n");
    printf("  -j, --json              Output in JSON format\n");
    printf("  -f, --force             Force operation without confirmation\n");
    printf("  -v, --verbose           Verbose output\n");
    printf("\nSnapshot Types:\n");
    printf("  full         Complete system snapshot (default)\n");
    printf("  incremental  Incremental changes since last snapshot\n");
    printf("  boot         Boot partition only\n");
    printf("  data         Data partition only\n");
    printf("\nExamples:\n");
    printf("  %s --create \"Before system update\"     Create full snapshot\n", program_name);
    printf("  %s --list                              List all snapshots\n", program_name);
    printf("  %s --delete snapshot_1234567890        Delete specific snapshot\n", program_name);
    printf("  %s --create \"Boot backup\" --type boot  Create boot snapshot\n", program_name);
}

static oaos_snapshot_type_t parse_snapshot_type(const char* type_str) {
    if (strcasecmp(type_str, "full") == 0) {
        return OAOS_SNAPSHOT_TYPE_FULL;
    } else if (strcasecmp(type_str, "incremental") == 0) {
        return OAOS_SNAPSHOT_TYPE_INCREMENTAL;
    } else if (strcasecmp(type_str, "boot") == 0) {
        return OAOS_SNAPSHOT_TYPE_BOOT;
    } else if (strcasecmp(type_str, "data") == 0) {
        return OAOS_SNAPSHOT_TYPE_DATA;
    }
    return OAOS_SNAPSHOT_TYPE_FULL;  // Default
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

static void print_snapshots_human(const oaos_system_snapshot_t* snapshots, int count, int verbose) {
    if (count == 0) {
        printf("No system snapshots found.\n");
        return;
    }
    
    printf("System Snapshots (%d total):\n", count);
    printf("============================\n\n");
    
    for (int i = 0; i < count; i++) {
        const oaos_system_snapshot_t* snap = &snapshots[i];
        
        // Status indicators
        const char* current_icon = snap->is_current ? "🔵" : "⚪";
        const char* type_icon;
        switch (snap->type) {
            case OAOS_SNAPSHOT_TYPE_FULL: type_icon = "💾"; break;
            case OAOS_SNAPSHOT_TYPE_INCREMENTAL: type_icon = "📊"; break;
            case OAOS_SNAPSHOT_TYPE_BOOT: type_icon = "🥾"; break;
            case OAOS_SNAPSHOT_TYPE_DATA: type_icon = "📁"; break;
            default: type_icon = "❓"; break;
        }
        
        printf("%s %s %s\n", current_icon, type_icon, snap->snapshot_id);
        printf("   Description: %s\n", snap->description);
        printf("   Created: %s", ctime(&snap->created));
        printf("   Type: %s\n", oaos_snapshot_type_to_string(snap->type));
        
        // Format size
        char size_str[64];
        oaos_update_format_bytes(snap->size_bytes, size_str, sizeof(size_str));
        printf("   Size: %s\n", size_str);
        
        printf("   Bootable: %s\n", snap->is_bootable ? "Yes" : "No");
        
        if (snap->is_current) {
            printf("   Status: ⭐ Current system state\n");
        }
        
        if (verbose && strlen(snap->partition_info) > 0) {
            printf("   Partitions: %s\n", snap->partition_info);
        }
        
        printf("\n");
    }
    
    printf("Legend:\n");
    printf("  🔵 Current system  ⚪ Available snapshot\n");
    printf("  💾 Full  📊 Incremental  🥾 Boot  📁 Data\n");
}

static int confirm_snapshot_creation(const char* description, oaos_snapshot_type_t type, int force) {
    if (force) {
        return 1;
    }
    
    printf("Create %s snapshot: \"%s\"\n", 
           oaos_snapshot_type_to_string(type), description);
    
    if (type == OAOS_SNAPSHOT_TYPE_FULL) {
        printf("This will create a complete system snapshot.\n");
        printf("Depending on system size, this may take several minutes.\n");
    } else if (type == OAOS_SNAPSHOT_TYPE_INCREMENTAL) {
        printf("This will create an incremental snapshot of changes.\n");
    }
    
    printf("Continue? [Y/n]: ");
    
    char response[10];
    if (fgets(response, sizeof(response), stdin) == NULL) {
        return 1;  // Default to yes
    }
    
    return !(response[0] == 'n' || response[0] == 'N');
}

static int confirm_snapshot_deletion(const char* snapshot_id, int force) {
    if (force) {
        return 1;
    }
    
    printf("⚠️  Delete snapshot: %s\n", snapshot_id);
    printf("This operation cannot be undone.\n");
    printf("Are you sure? [y/N]: ");
    
    char response[10];
    if (fgets(response, sizeof(response), stdin) == NULL) {
        return 0;
    }
    
    return (response[0] == 'y' || response[0] == 'Y');
}

int main(int argc, char* argv[]) {
    const char* create_description = NULL;
    const char* delete_snapshot_id = NULL;
    int list_snapshots = 0;
    int json_output = 0;
    int force = 0;
    int verbose = 0;
    oaos_snapshot_type_t snapshot_type = OAOS_SNAPSHOT_TYPE_FULL;
    
    // Parse command line options
    static struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {"create", required_argument, 0, 'c'},
        {"list", no_argument, 0, 'l'},
        {"delete", required_argument, 0, 'd'},
        {"type", required_argument, 0, 't'},
        {"json", no_argument, 0, 'j'},
        {"force", no_argument, 0, 'f'},
        {"verbose", no_argument, 0, 'v'},
        {0, 0, 0, 0}
    };
    
    int c;
    while ((c = getopt_long(argc, argv, "hc:ld:t:jfv", long_options, NULL)) != -1) {
        switch (c) {
            case 'h':
                print_usage(argv[0]);
                return 0;
            case 'c':
                create_description = optarg;
                break;
            case 'l':
                list_snapshots = 1;
                break;
            case 'd':
                delete_snapshot_id = optarg;
                break;
            case 't':
                snapshot_type = parse_snapshot_type(optarg);
                break;
            case 'j':
                json_output = 1;
                break;
            case 'f':
                force = 1;
                break;
            case 'v':
                verbose = 1;
                break;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }
    
    // Check that at least one operation is specified
    if (!create_description && !list_snapshots && !delete_snapshot_id) {
        list_snapshots = 1;  // Default to listing snapshots
    }
    
    if (!json_output && !list_snapshots) {
        printf("Open Android OS Snapshot Manager\n");
        printf("================================\n\n");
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
    
    int exit_code = 0;
    
    // Create snapshot
    if (create_description) {
        if (!confirm_snapshot_creation(create_description, snapshot_type, force)) {
            printf("Snapshot creation cancelled.\n");
            oaos_update_cleanup();
            return 0;
        }
        
        if (!json_output) {
            printf("Creating %s snapshot...\n", oaos_snapshot_type_to_string(snapshot_type));
            printf("Description: %s\n", create_description);
            printf("This may take a few minutes...\n\n");
        }
        
        char snapshot_id[64];
        int result = oaos_update_create_snapshot(create_description, snapshot_type, snapshot_id);
        
        if (result != 0) {
            if (!json_output) {
                fprintf(stderr, "Error: Failed to create snapshot (code: %d)\n", result);
            } else {
                printf("{\"error\": \"Failed to create snapshot\", \"error_code\": %d}\n", result);
            }
            exit_code = 1;
        } else {
            if (json_output) {
                printf("{\"success\": true, \"snapshot_id\": \"%s\"}\n", snapshot_id);
            } else {
                printf("✅ Snapshot created successfully!\n");
                printf("   Snapshot ID: %s\n", snapshot_id);
                printf("   Description: %s\n", create_description);
                printf("   Type: %s\n", oaos_snapshot_type_to_string(snapshot_type));
                printf("\nTo rollback to this snapshot:\n");
                printf("   update_rollback %s\n", snapshot_id);
            }
        }
    }
    
    // Delete snapshot
    if (delete_snapshot_id) {
        if (!confirm_snapshot_deletion(delete_snapshot_id, force)) {
            printf("Snapshot deletion cancelled.\n");
            oaos_update_cleanup();
            return 0;
        }
        
        int result = oaos_update_delete_snapshot(delete_snapshot_id);
        
        if (result != 0) {
            if (!json_output) {
                fprintf(stderr, "Error: Failed to delete snapshot (code: %d)\n", result);
            } else {
                printf("{\"error\": \"Failed to delete snapshot\", \"error_code\": %d}\n", result);
            }
            exit_code = 1;
        } else {
            if (json_output) {
                printf("{\"success\": true, \"deleted_snapshot\": \"%s\"}\n", delete_snapshot_id);
            } else {
                printf("✅ Snapshot deleted successfully: %s\n", delete_snapshot_id);
            }
        }
    }
    
    // List snapshots
    if (list_snapshots) {
        oaos_system_snapshot_t snapshots[20];
        int snapshot_count = oaos_update_list_snapshots(snapshots, 20);
        
        if (snapshot_count < 0) {
            if (!json_output) {
                fprintf(stderr, "Error: Failed to list snapshots (code: %d)\n", snapshot_count);
            } else {
                printf("{\"error\": \"Failed to list snapshots\", \"error_code\": %d}\n", snapshot_count);
            }
            exit_code = 1;
        } else {
            if (json_output) {
                print_snapshots_json(snapshots, snapshot_count);
            } else {
                print_snapshots_human(snapshots, snapshot_count, verbose);
                
                if (snapshot_count > 0) {
                    printf("\nSnapshot Management Commands:\n");
                    printf("  Create: %s --create \"Description\"\n", argv[0]);
                    printf("  Delete: %s --delete <snapshot_id>\n", argv[0]);
                    printf("  Rollback: update_rollback <snapshot_id>\n");
                }
            }
        }
    }
    
    // Cleanup
    oaos_update_cleanup();
    
    return exit_code;
}