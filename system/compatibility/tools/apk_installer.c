/*
 * Open Android OS APK Installer Tool
 * 
 * Command-line tool for installing Android APK packages
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <unistd.h>

#include "oaos/art_integration.h"

static void print_usage(const char* program_name) {
    printf("Usage: %s [OPTIONS] <apk_file>\n", program_name);
    printf("\nOptions:\n");
    printf("  -h, --help              Show this help message\n");
    printf("  -t, --type TYPE         Installation type (user, system, privileged)\n");
    printf("  -p, --package NAME      Override package name\n");
    printf("  -r, --replace           Replace existing installation\n");
    printf("  -f, --force             Force installation without verification\n");
    printf("  -v, --verbose           Verbose output\n");
    printf("  -q, --quiet             Quiet mode with minimal output\n");
    printf("\nInstallation Types:\n");
    printf("  user         User application (default)\n");
    printf("  system       System application\n");
    printf("  privileged   Privileged system application\n");
    printf("\nExamples:\n");
    printf("  %s app.apk                          Install user app\n", program_name);
    printf("  %s --type system system_app.apk     Install system app\n", program_name);
    printf("  %s --replace --verbose app.apk      Replace existing with verbose output\n", program_name);
}

static oaos_install_type_t parse_install_type(const char* type_str) {
    if (strcasecmp(type_str, "user") == 0) {
        return OAOS_INSTALL_TYPE_USER;
    } else if (strcasecmp(type_str, "system") == 0) {
        return OAOS_INSTALL_TYPE_SYSTEM;
    } else if (strcasecmp(type_str, "privileged") == 0) {
        return OAOS_INSTALL_TYPE_PRIVILEGED;
    }
    return OAOS_INSTALL_TYPE_USER;  // Default
}

static void print_apk_info(const oaos_apk_package_t* package, int verbose) {
    printf("APK Information:\n");
    printf("================\n");
    printf("Package Name: %s\n", package->package_name);
    printf("Version: %s (%d)\n", package->version_name, package->version_code);
    printf("Install Type: %s\n", oaos_install_type_to_string(package->install_type));
    
    if (verbose) {
        printf("APK Path: %s\n", package->apk_path);
        printf("Data Directory: %s\n", package->data_dir);
        printf("Native Lib Directory: %s\n", package->native_lib_dir);
        
        char size_str[64];
        oaos_art_format_memory(package->apk_size_bytes / 1024, size_str, sizeof(size_str));
        printf("APK Size: %s\n", size_str);
        
        printf("UID/GID: %u/%u\n", package->uid, package->gid);
        printf("System App: %s\n", package->is_system_app ? "Yes" : "No");
        printf("Enabled: %s\n", package->is_enabled ? "Yes" : "No");
        
        printf("\nPermissions:\n");
        printf("  Internet: %s\n", package->permissions.internet ? "✓" : "✗");
        printf("  Camera: %s\n", package->permissions.camera ? "✓" : "✗");
        printf("  Microphone: %s\n", package->permissions.microphone ? "✓" : "✗");
        printf("  Location: %s\n", package->permissions.location ? "✓" : "✗");
        printf("  Contacts: %s\n", package->permissions.contacts ? "✓" : "✗");
        printf("  Storage (Read): %s\n", package->permissions.read_external_storage ? "✓" : "✗");
        printf("  Storage (Write): %s\n", package->permissions.write_external_storage ? "✓" : "✗");
    }
}

int main(int argc, char* argv[]) {
    oaos_install_type_t install_type = OAOS_INSTALL_TYPE_USER;
    const char* package_name = NULL;
    const char* apk_file = NULL;
    int replace_existing = 0;
    int force_install = 0;
    int verbose = 0;
    int quiet = 0;
    
    // Parse command line options
    static struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {"type", required_argument, 0, 't'},
        {"package", required_argument, 0, 'p'},
        {"replace", no_argument, 0, 'r'},
        {"force", no_argument, 0, 'f'},
        {"verbose", no_argument, 0, 'v'},
        {"quiet", no_argument, 0, 'q'},
        {0, 0, 0, 0}
    };
    
    int c;
    while ((c = getopt_long(argc, argv, "ht:p:rfvq", long_options, NULL)) != -1) {
        switch (c) {
            case 'h':
                print_usage(argv[0]);
                return 0;
            case 't':
                install_type = parse_install_type(optarg);
                break;
            case 'p':
                package_name = optarg;
                break;
            case 'r':
                replace_existing = 1;
                break;
            case 'f':
                force_install = 1;
                break;
            case 'v':
                verbose = 1;
                break;
            case 'q':
                quiet = 1;
                break;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }
    
    // Check for required APK file argument
    if (optind >= argc) {
        fprintf(stderr, "Error: APK file required\n");
        print_usage(argv[0]);
        return 1;
    }
    
    apk_file = argv[optind];
    
    // Check if APK file exists
    if (access(apk_file, F_OK) != 0) {
        fprintf(stderr, "Error: APK file not found: %s\n", apk_file);
        return 1;
    }
    
    if (!quiet) {
        printf("Open Android OS APK Installer\n");
        printf("APK File: %s\n", apk_file);
        printf("Install Type: %s\n", oaos_install_type_to_string(install_type));
        if (package_name) {
            printf("Package Name: %s\n", package_name);
        }
        printf("\n");
    }
    
    // Initialize ART integration
    if (oaos_art_init() != 0) {
        fprintf(stderr, "Error: Failed to connect to ART Integration service\n");
        fprintf(stderr, "Make sure the art_integration service is running\n");
        return 1;
    }
    
    // Parse APK to get package information
    oaos_apk_package_t package_info;
    if (oaos_art_parse_apk(apk_file, &package_info) != 0) {
        fprintf(stderr, "Error: Failed to parse APK file\n");
        oaos_art_cleanup();
        return 1;
    }
    
    // Use parsed package name if not overridden
    if (!package_name) {
        package_name = package_info.package_name;
    }
    
    if (!quiet) {
        print_apk_info(&package_info, verbose);
        printf("\n");
    }
    
    // Check if package is already installed
    if (!replace_existing && oaos_art_is_package_installed(package_name) == 1) {
        fprintf(stderr, "Error: Package already installed: %s\n", package_name);
        fprintf(stderr, "Use --replace to replace existing installation\n");
        oaos_art_cleanup();
        return 1;
    }
    
    // Verify APK signature if not forcing
    if (!force_install) {
        if (!quiet) {
            printf("Verifying APK signature...\n");
        }
        
        if (oaos_art_verify_apk(apk_file) != 0) {
            fprintf(stderr, "Error: APK signature verification failed\n");
            fprintf(stderr, "Use --force to skip verification\n");
            oaos_art_cleanup();
            return 1;
        }
        
        if (verbose) {
            printf("✓ APK signature verified\n");
        }
    }
    
    // Install APK
    if (!quiet) {
        printf("Installing APK package...\n");
        if (verbose) {
            printf("Creating application sandbox...\n");
            printf("Setting up data directories...\n");
            printf("Optimizing DEX files...\n");
        }
    }
    
    int result = oaos_art_install_apk(apk_file, package_name, install_type);
    
    if (result != 0) {
        fprintf(stderr, "Error: APK installation failed (code: %d)\n", result);
        oaos_art_cleanup();
        return 1;
    }
    
    // Installation successful
    if (!quiet) {
        printf("✅ APK installed successfully!\n");
        printf("Package: %s\n", package_name);
        printf("Type: %s\n", oaos_install_type_to_string(install_type));
        
        // Get updated package information
        oaos_apk_package_t installed_package;
        if (oaos_art_get_package_info(package_name, &installed_package) == 0) {
            printf("UID: %u\n", installed_package.uid);
            printf("Data Directory: %s\n", installed_package.data_dir);
            
            if (verbose) {
                printf("\nSandbox Configuration:\n");
                printf("  Memory Limit: %u MB\n", installed_package.sandbox_profile.memory_limit_mb);
                printf("  CPU Limit: %u%%\n", installed_package.sandbox_profile.cpu_limit_percent);
                printf("  Network Access: %s\n", 
                       installed_package.sandbox_profile.network_access ? "Allowed" : "Denied");
                printf("  Filesystem Access: %s\n", 
                       installed_package.sandbox_profile.filesystem_access ? "Full" : "Restricted");
            }
        }
        
        printf("\nTo launch the application:\n");
        printf("  android_launcher %s <activity_name>\n", package_name);
    }
    
    // Cleanup
    oaos_art_cleanup();
    
    return 0;
}