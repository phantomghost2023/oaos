/*
 * Open Android OS Update Install Tool
 * 
 * Command-line tool for downloading and installing system updates
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <unistd.h>

#include "oaos/update.h"

static void print_usage(const char* program_name) {
    printf("Usage: %s [OPTIONS] <package_id>\n", program_name);
    printf("\nOptions:\n");
    printf("  -h, --help              Show this help message\n");
    printf("  -d, --download-only     Download update but don't install\n");
    printf("  -s, --create-snapshot   Create system snapshot before installation\n");
    printf("  -f, --force             Skip compatibility checks and force installation\n");
    printf("  -p, --path PATH         Specify download/install path\n");
    printf("  -y, --yes               Assume yes to all prompts\n");
    printf("  -q, --quiet             Quiet mode with minimal output\n");
    printf("\nExamples:\n");
    printf("  %s oaos-system-2024.1.1                    Install system update\n", program_name);
    printf("  %s --download-only oaos-system-2024.1.1    Download update only\n", program_name);
    printf("  %s --create-snapshot oaos-system-2024.1.1  Create snapshot before install\n", program_name);
}

static int confirm_installation(const char* package_id, int assume_yes) {
    if (assume_yes) {
        return 1;
    }
    
    printf("\nThis will install update package: %s\n", package_id);
    printf("The installation may require a system reboot.\n");
    printf("Do you want to continue? [y/N]: ");
    
    char response[10];
    if (fgets(response, sizeof(response), stdin) == NULL) {
        return 0;
    }
    
    return (response[0] == 'y' || response[0] == 'Y');
}

static int confirm_snapshot_creation(int assume_yes) {
    if (assume_yes) {
        return 1;
    }
    
    printf("\nCreating a system snapshot is recommended before installing updates.\n");
    printf("This allows you to rollback if the update causes issues.\n");
    printf("Create system snapshot? [Y/n]: ");
    
    char response[10];
    if (fgets(response, sizeof(response), stdin) == NULL) {
        return 1;  // Default to yes
    }
    
    return !(response[0] == 'n' || response[0] == 'N');
}

int main(int argc, char* argv[]) {
    int download_only = 0;
    int create_snapshot = 0;
    int force_install = 0;
    int assume_yes = 0;
    int quiet = 0;
    char download_path[512] = "/tmp";
    const char* package_id = NULL;
    
    // Parse command line options
    static struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {"download-only", no_argument, 0, 'd'},
        {"create-snapshot", no_argument, 0, 's'},
        {"force", no_argument, 0, 'f'},
        {"path", required_argument, 0, 'p'},
        {"yes", no_argument, 0, 'y'},
        {"quiet", no_argument, 0, 'q'},
        {0, 0, 0, 0}
    };
    
    int c;
    while ((c = getopt_long(argc, argv, "hdsfp:yq", long_options, NULL)) != -1) {
        switch (c) {
            case 'h':
                print_usage(argv[0]);
                return 0;
            case 'd':
                download_only = 1;
                break;
            case 's':
                create_snapshot = 1;
                break;
            case 'f':
                force_install = 1;
                break;
            case 'p':
                strncpy(download_path, optarg, sizeof(download_path) - 1);
                break;
            case 'y':
                assume_yes = 1;
                break;
            case 'q':
                quiet = 1;
                break;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }
    
    // Check for required package ID argument
    if (optind >= argc) {
        fprintf(stderr, "Error: Package ID required\n");
        print_usage(argv[0]);
        return 1;
    }
    
    package_id = argv[optind];
    
    if (!quiet) {
        printf("Open Android OS Update Installer\n");
        printf("Package: %s\n", package_id);
        if (download_only) {
            printf("Mode: Download only\n");
        } else {
            printf("Mode: Download and install\n");
        }
        printf("\n");
    }
    
    // Initialize update manager
    if (oaos_update_init() != 0) {
        fprintf(stderr, "Error: Failed to connect to Update Manager\n");
        fprintf(stderr, "Make sure the update_manager service is running\n");
        return 1;
    }
    
    // Construct download path
    char full_download_path[512];
    snprintf(full_download_path, sizeof(full_download_path), 
             "%s/%s.img", download_path, package_id);
    
    // Download update
    if (!quiet) {
        printf("Downloading update package...\n");
    }
    
    int result = oaos_update_download(package_id, full_download_path);
    if (result != 0) {
        fprintf(stderr, "Error: Failed to download update (code: %d)\n", result);
        oaos_update_cleanup();
        return 1;
    }
    
    if (!quiet) {
        printf("✅ Update downloaded successfully: %s\n", full_download_path);
    }
    
    // If download-only mode, exit here
    if (download_only) {
        if (!quiet) {
            printf("\nDownload completed. To install the update, run:\n");
            printf("  %s %s --path %s\n", argv[0], package_id, download_path);
        }
        oaos_update_cleanup();
        return 0;
    }
    
    // Ask for installation confirmation (Requirement 4.1)
    if (!confirm_installation(package_id, assume_yes)) {
        printf("Installation cancelled by user.\n");
        oaos_update_cleanup();
        return 0;
    }
    
    // Ask about snapshot creation if not specified
    if (!create_snapshot) {
        create_snapshot = confirm_snapshot_creation(assume_yes);
    }
    
    // Install update with optional snapshot creation (Requirement 4.2)
    if (!quiet) {
        printf("\nInstalling update package...\n");
        if (create_snapshot) {
            printf("Creating system snapshot before installation...\n");
        }
    }
    
    char snapshot_id[64] = "";
    result = oaos_update_install(package_id, full_download_path, 
                                create_snapshot, snapshot_id);
    
    if (result != 0) {
        fprintf(stderr, "Error: Failed to install update (code: %d)\n", result);
        
        if (create_snapshot && strlen(snapshot_id) > 0) {
            fprintf(stderr, "System snapshot created: %s\n", snapshot_id);
            fprintf(stderr, "You can rollback using: update_rollback %s\n", snapshot_id);
        }
        
        oaos_update_cleanup();
        return 1;
    }
    
    // Installation successful
    if (!quiet) {
        printf("✅ Update installed successfully!\n");
        
        if (create_snapshot && strlen(snapshot_id) > 0) {
            printf("📸 System snapshot created: %s\n", snapshot_id);
            printf("   You can rollback using: update_rollback %s\n", snapshot_id);
        }
        
        // Check if reboot is required
        if (oaos_update_reboot_required()) {
            printf("\n⚠️  System reboot required to complete the update.\n");
            printf("   Please reboot your system when convenient.\n");
            
            if (!assume_yes) {
                printf("\nReboot now? [y/N]: ");
                char response[10];
                if (fgets(response, sizeof(response), stdin) != NULL) {
                    if (response[0] == 'y' || response[0] == 'Y') {
                        printf("Rebooting system...\n");
                        system("reboot");
                    }
                }
            }
        } else {
            printf("\n✅ Update completed successfully. No reboot required.\n");
        }
    }
    
    // Cleanup downloaded file
    if (access(full_download_path, F_OK) == 0) {
        unlink(full_download_path);
    }
    
    // Cleanup
    oaos_update_cleanup();
    
    return 0;
}