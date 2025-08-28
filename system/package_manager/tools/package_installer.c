#include "oaos/package_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <unistd.h>

static bool g_verbose = false;
static bool g_force = false;

void print_usage(const char* program_name) {
    printf("Usage: %s [OPTIONS] COMMAND [ARGS]\n", program_name);
    printf("OAOS Package Installer - Install and manage Android applications\n\n");
    
    printf("Commands:\n");
    printf("  install <apk_file>           Install APK from file\n");
    printf("  install-store <package> <store>  Install from app store\n");
    printf("  uninstall <package>          Uninstall package\n");
    printf("  list                         List installed packages\n");
    printf("  search <query> [store]       Search for packages\n");
    printf("  info <package>               Show package information\n");
    printf("  verify <apk_file>            Verify APK signature\n");
    printf("  sideload <apk_file>          Sideload APK (requires sideloading enabled)\n");
    
    printf("\nOptions:\n");
    printf("  -h, --help                   Show this help message\n");
    printf("  -v, --verbose                Enable verbose output\n");
    printf("  -f, --force                  Force installation (bypass some checks)\n");
    printf("  --enable-sideload            Enable sideloading\n");
    printf("  --disable-sideload           Disable sideloading\n");
}

void install_progress_callback(const char* package_name, int progress_percent, 
                              const char* status_message, void* user_data) {
    (void)user_data;
    if (g_verbose) {
        printf("[%s] %d%% - %s\n", package_name, progress_percent, status_message);
    } else {
        printf("\rInstalling %s: %d%%", package_name, progress_percent);
        if (progress_percent == 100) {
            printf("\n");
        }
        fflush(stdout);
    }
}

int cmd_install(const char* apk_file) {
    printf("Installing APK: %s\n", apk_file);
    
    int result = oaos_package_install(apk_file, install_progress_callback, NULL);
    
    switch (result) {
        case OAOS_PKG_SUCCESS:
            printf("Installation completed successfully\n");
            return 0;
        case OAOS_PKG_ERROR_INVALID_APK:
            printf("Error: Invalid APK file\n");
            return 1;
        case OAOS_PKG_ERROR_SIGNATURE:
            printf("Error: APK signature verification failed\n");
            return 1;
        case OAOS_PKG_ERROR_ALREADY_INSTALLED:
            printf("Error: Package is already installed\n");
            return 1;
        case OAOS_PKG_ERROR_STORAGE:
            printf("Error: Insufficient storage space\n");
            return 1;
        default:
            printf("Error: Installation failed (%d)\n", result);
            return 1;
    }
}

int cmd_install_store(const char* package_name, const char* store_name) {
    printf("Installing %s from %s\n", package_name, store_name);
    
    int result = oaos_package_install_from_store(package_name, store_name, 
                                                 install_progress_callback, NULL);
    
    switch (result) {
        case OAOS_PKG_SUCCESS:
            printf("Installation completed successfully\n");
            return 0;
        case OAOS_PKG_ERROR_NOT_FOUND:
            printf("Error: Package not found in store\n");
            return 1;
        case OAOS_PKG_ERROR_STORE_UNAVAILABLE:
            printf("Error: App store unavailable\n");
            return 1;
        case OAOS_PKG_ERROR_NETWORK:
            printf("Error: Network error during download\n");
            return 1;
        default:
            printf("Error: Installation failed (%d)\n", result);
            return 1;
    }
}

int cmd_uninstall(const char* package_name) {
    printf("Uninstalling package: %s\n", package_name);
    
    int result = oaos_package_uninstall(package_name);
    
    switch (result) {
        case OAOS_PKG_SUCCESS:
            printf("Package uninstalled successfully\n");
            return 0;
        case OAOS_PKG_ERROR_NOT_FOUND:
            printf("Error: Package not found\n");
            return 1;
        case OAOS_PKG_ERROR_SYSTEM_APP:
            printf("Error: Cannot uninstall system application\n");
            return 1;
        default:
            printf("Error: Uninstallation failed (%d)\n", result);
            return 1;
    }
}

int cmd_list(void) {
    oaos_package_info_t* packages = NULL;
    int count = 0;
    
    int result = oaos_package_list_installed(&packages, &count);
    if (result != OAOS_PKG_SUCCESS) {
        printf("Error: Failed to list packages (%d)\n", result);
        return 1;
    }
    
    if (count == 0) {
        printf("No packages installed\n");
        return 0;
    }
    
    printf("Installed packages (%d):\n", count);
    printf("%-30s %-15s %-10s %s\n", "Package Name", "Version", "Type", "Status");
    printf("%-30s %-15s %-10s %s\n", "------------", "-------", "----", "------");
    
    for (int i = 0; i < count; i++) {
        printf("%-30s %-15s %-10s %s\n",
               packages[i].package_name ? packages[i].package_name : "N/A",
               packages[i].version_name ? packages[i].version_name : "N/A",
               packages[i].system_app ? "System" : "User",
               packages[i].enabled ? "Enabled" : "Disabled");
    }
    
    oaos_package_list_free(packages, count);
    return 0;
}

int cmd_search(const char* query, const char* store_name) {
    if (!store_name) {
        store_name = "F-Droid"; // Default store
    }
    
    printf("Searching for '%s' in %s...\n", query, store_name);
    
    oaos_package_info_t* packages = NULL;
    int count = 0;
    
    int result = oaos_package_search(query, store_name, &packages, &count);
    if (result != OAOS_PKG_SUCCESS) {
        printf("Error: Search failed (%d)\n", result);
        return 1;
    }
    
    if (count == 0) {
        printf("No packages found matching '%s'\n", query);
        return 0;
    }
    
    printf("Found %d packages:\n", count);
    printf("%-30s %-15s %s\n", "Package Name", "Version", "Description");
    printf("%-30s %-15s %s\n", "------------", "-------", "-----------");
    
    for (int i = 0; i < count; i++) {
        printf("%-30s %-15s %s\n",
               packages[i].package_name ? packages[i].package_name : "N/A",
               packages[i].version_name ? packages[i].version_name : "N/A",
               packages[i].description ? packages[i].description : "No description");
    }
    
    oaos_package_list_free(packages, count);
    return 0;
}

int cmd_info(const char* package_name) {
    oaos_package_info_t* info = NULL;
    
    int result = oaos_package_get_info(package_name, &info);
    if (result != OAOS_PKG_SUCCESS) {
        printf("Error: Package not found\n");
        return 1;
    }
    
    printf("Package Information:\n");
    printf("  Name: %s\n", info->package_name ? info->package_name : "N/A");
    printf("  Label: %s\n", info->label ? info->label : "N/A");
    printf("  Version: %s (%d)\n", 
           info->version_name ? info->version_name : "N/A", 
           info->version_code);
    printf("  Description: %s\n", info->description ? info->description : "N/A");
    printf("  Size: %lu bytes\n", info->size);
    printf("  Type: %s\n", info->system_app ? "System" : "User");
    printf("  Status: %s\n", info->enabled ? "Enabled" : "Disabled");
    
    if (info->install_time > 0) {
        printf("  Installed: %s", ctime(&info->install_time));
    }
    
    if (info->update_time > 0) {
        printf("  Updated: %s", ctime(&info->update_time));
    }
    
    oaos_package_info_free(info);
    free(info);
    return 0;
}

int cmd_verify(const char* apk_file) {
    printf("Verifying APK: %s\n", apk_file);
    
    oaos_signature_info_t* signature = NULL;
    int result = oaos_apk_verify_signature(apk_file, &signature);
    
    if (result != OAOS_PKG_SUCCESS) {
        printf("Error: Failed to verify signature (%d)\n", result);
        return 1;
    }
    
    printf("Signature Information:\n");
    printf("  Valid: %s\n", signature->is_valid ? "Yes" : "No");
    printf("  Trusted: %s\n", signature->is_trusted ? "Yes" : "No");
    printf("  Hash: %s\n", signature->signature_hash ? signature->signature_hash : "N/A");
    printf("  Issuer: %s\n", signature->issuer ? signature->issuer : "N/A");
    printf("  Subject: %s\n", signature->subject ? signature->subject : "N/A");
    
    if (signature->valid_from > 0) {
        printf("  Valid from: %s", ctime(&signature->valid_from));
    }
    
    if (signature->valid_to > 0) {
        printf("  Valid to: %s", ctime(&signature->valid_to));
    }
    
    oaos_signature_info_free(signature);
    free(signature);
    
    return signature->is_valid ? 0 : 1;
}

int cmd_sideload(const char* apk_file) {
    if (!oaos_sideload_is_enabled()) {
        printf("Error: Sideloading is disabled. Use --enable-sideload to enable it.\n");
        return 1;
    }
    
    printf("Sideloading APK: %s\n", apk_file);
    printf("WARNING: Sideloading apps from unknown sources may pose security risks.\n");
    
    int result = oaos_sideload_install(apk_file, g_force, install_progress_callback, NULL);
    
    switch (result) {
        case OAOS_PKG_SUCCESS:
            printf("Sideloading completed successfully\n");
            return 0;
        case OAOS_PKG_ERROR_SIDELOAD_DISABLED:
            printf("Error: Sideloading is disabled\n");
            return 1;
        default:
            printf("Error: Sideloading failed (%d)\n", result);
            return 1;
    }
}

int main(int argc, char* argv[]) {
    static struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {"verbose", no_argument, 0, 'v'},
        {"force", no_argument, 0, 'f'},
        {"enable-sideload", no_argument, 0, 1001},
        {"disable-sideload", no_argument, 0, 1002},
        {0, 0, 0, 0}
    };
    
    int c;
    bool enable_sideload = false;
    bool disable_sideload = false;
    
    while ((c = getopt_long(argc, argv, "hvf", long_options, NULL)) != -1) {
        switch (c) {
            case 'h':
                print_usage(argv[0]);
                return 0;
            case 'v':
                g_verbose = true;
                break;
            case 'f':
                g_force = true;
                break;
            case 1001:
                enable_sideload = true;
                break;
            case 1002:
                disable_sideload = true;
                break;
            case '?':
                print_usage(argv[0]);
                return 1;
            default:
                break;
        }
    }
    
    if (optind >= argc) {
        print_usage(argv[0]);
        return 1;
    }
    
    // Initialize package manager
    int result = oaos_package_manager_init();
    if (result != OAOS_PKG_SUCCESS) {
        printf("Error: Failed to initialize package manager (%d)\n", result);
        return 1;
    }
    
    // Handle sideload enable/disable
    if (enable_sideload) {
        oaos_sideload_enable(true);
        printf("Sideloading enabled\n");
    }
    
    if (disable_sideload) {
        oaos_sideload_enable(false);
        printf("Sideloading disabled\n");
    }
    
    // Parse command
    const char* command = argv[optind];
    int exit_code = 0;
    
    if (strcmp(command, "install") == 0) {
        if (optind + 1 >= argc) {
            printf("Error: APK file required\n");
            exit_code = 1;
        } else {
            exit_code = cmd_install(argv[optind + 1]);
        }
    } else if (strcmp(command, "install-store") == 0) {
        if (optind + 2 >= argc) {
            printf("Error: Package name and store name required\n");
            exit_code = 1;
        } else {
            exit_code = cmd_install_store(argv[optind + 1], argv[optind + 2]);
        }
    } else if (strcmp(command, "uninstall") == 0) {
        if (optind + 1 >= argc) {
            printf("Error: Package name required\n");
            exit_code = 1;
        } else {
            exit_code = cmd_uninstall(argv[optind + 1]);
        }
    } else if (strcmp(command, "list") == 0) {
        exit_code = cmd_list();
    } else if (strcmp(command, "search") == 0) {
        if (optind + 1 >= argc) {
            printf("Error: Search query required\n");
            exit_code = 1;
        } else {
            const char* store = (optind + 2 < argc) ? argv[optind + 2] : NULL;
            exit_code = cmd_search(argv[optind + 1], store);
        }
    } else if (strcmp(command, "info") == 0) {
        if (optind + 1 >= argc) {
            printf("Error: Package name required\n");
            exit_code = 1;
        } else {
            exit_code = cmd_info(argv[optind + 1]);
        }
    } else if (strcmp(command, "verify") == 0) {
        if (optind + 1 >= argc) {
            printf("Error: APK file required\n");
            exit_code = 1;
        } else {
            exit_code = cmd_verify(argv[optind + 1]);
        }
    } else if (strcmp(command, "sideload") == 0) {
        if (optind + 1 >= argc) {
            printf("Error: APK file required\n");
            exit_code = 1;
        } else {
            exit_code = cmd_sideload(argv[optind + 1]);
        }
    } else {
        printf("Error: Unknown command '%s'\n", command);
        print_usage(argv[0]);
        exit_code = 1;
    }
    
    // Cleanup
    oaos_package_manager_cleanup();
    
    return exit_code;
}