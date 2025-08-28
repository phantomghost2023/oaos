/*
 * Open Android OS Android Application Launcher
 * 
 * Command-line tool for launching Android applications
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <unistd.h>
#include <signal.h>

#include "oaos/art_integration.h"

static void print_usage(const char* program_name) {
    printf("Usage: %s [OPTIONS] <package_name> [activity_name]\n", program_name);
    printf("\nOptions:\n");
    printf("  -h, --help              Show this help message\n");
    printf("  -l, --list              List installed packages\n");
    printf("  -p, --processes         List running Android processes\n");
    printf("  -s, --stop              Stop application instead of launching\n");
    printf("  -f, --force-stop        Force stop application\n");
    printf("  -i, --info              Show package information\n");
    printf("  -v, --verbose           Verbose output\n");
    printf("  -q, --quiet             Quiet mode with minimal output\n");
    printf("\nExamples:\n");
    printf("  %s --list                           List all installed packages\n", program_name);
    printf("  %s com.example.app MainActivity     Launch specific activity\n", program_name);
    printf("  %s --stop com.example.app           Stop application\n", program_name);
    printf("  %s --info com.example.app           Show package information\n", program_name);
}

static void print_package_list(const oaos_apk_package_t* packages, int count, int verbose) {
    if (count == 0) {
        printf("No Android packages installed.\n");
        return;
    }
    
    printf("Installed Android Packages (%d total):\n", count);
    printf("======================================\n\n");
    
    for (int i = 0; i < count; i++) {
        const oaos_apk_package_t* pkg = &packages[i];
        
        // Status indicators
        const char* type_icon;
        switch (pkg->install_type) {
            case OAOS_INSTALL_TYPE_USER: type_icon = "👤"; break;
            case OAOS_INSTALL_TYPE_SYSTEM: type_icon = "⚙️"; break;
            case OAOS_INSTALL_TYPE_PRIVILEGED: type_icon = "🔐"; break;
            default: type_icon = "❓"; break;
        }
        
        const char* status_icon = pkg->is_enabled ? "✅" : "❌";
        
        printf("%s %s %s\n", type_icon, status_icon, pkg->package_name);
        printf("   Version: %s (%d)\n", pkg->version_name, pkg->version_code);
        printf("   Type: %s\n", oaos_install_type_to_string(pkg->install_type));
        
        if (verbose) {
            char apk_size[64], data_size[64];
            oaos_art_format_memory(pkg->apk_size_bytes / 1024, apk_size, sizeof(apk_size));
            oaos_art_format_memory(pkg->data_size_bytes / 1024, data_size, sizeof(data_size));
            
            printf("   APK Size: %s\n", apk_size);
            printf("   Data Size: %s\n", data_size);
            printf("   UID: %u\n", pkg->uid);
            printf("   Data Dir: %s\n", pkg->data_dir);
            printf("   Installed: %s", ctime(&pkg->installed_time));
            if (pkg->last_used_time > 0) {
                printf("   Last Used: %s", ctime(&pkg->last_used_time));
            }
        }
        
        printf("\n");
    }
    
    printf("Legend: 👤 User  ⚙️ System  🔐 Privileged  ✅ Enabled  ❌ Disabled\n");
}

static void print_process_list(const oaos_android_process_t* processes, int count, int verbose) {
    if (count == 0) {
        printf("No Android processes running.\n");
        return;
    }
    
    printf("Running Android Processes (%d total):\n", count);
    printf("=====================================\n\n");
    
    for (int i = 0; i < count; i++) {
        const oaos_android_process_t* proc = &processes[i];
        
        // State indicator
        const char* state_icon;
        switch (proc->state) {
            case OAOS_APP_STATE_RUNNING: state_icon = "🟢"; break;
            case OAOS_APP_STATE_PAUSED: state_icon = "🟡"; break;
            case OAOS_APP_STATE_STOPPED: state_icon = "🔴"; break;
            case OAOS_APP_STATE_CRASHED: state_icon = "💥"; break;
            default: state_icon = "❓"; break;
        }
        
        printf("%s PID %d: %s\n", state_icon, proc->pid, proc->package_name);
        printf("   Process: %s\n", proc->process_name);
        if (strlen(proc->activity_name) > 0) {
            printf("   Activity: %s\n", proc->activity_name);
        }
        printf("   State: %s\n", oaos_app_state_to_string(proc->state));
        
        if (verbose) {
            char memory_str[64];
            oaos_art_format_memory(proc->memory_usage_kb, memory_str, sizeof(memory_str));
            
            printf("   Memory: %s\n", memory_str);
            printf("   CPU: %u%%\n", proc->cpu_usage_percent);
            printf("   Threads: %u\n", proc->thread_count);
            printf("   UID/GID: %u/%u\n", proc->uid, proc->gid);
            printf("   Started: %s", ctime(&proc->started_time));
        }
        
        printf("\n");
    }
    
    printf("Legend: 🟢 Running  🟡 Paused  🔴 Stopped  💥 Crashed\n");
}

static void print_package_info(const oaos_apk_package_t* package, int verbose) {
    printf("Package Information: %s\n", package->package_name);
    printf("===================================\n");
    printf("Version: %s (%d)\n", package->version_name, package->version_code);
    printf("Install Type: %s\n", oaos_install_type_to_string(package->install_type));
    printf("Status: %s\n", package->is_enabled ? "Enabled" : "Disabled");
    printf("System App: %s\n", package->is_system_app ? "Yes" : "No");
    
    char apk_size[64], data_size[64];
    oaos_art_format_memory(package->apk_size_bytes / 1024, apk_size, sizeof(apk_size));
    oaos_art_format_memory(package->data_size_bytes / 1024, data_size, sizeof(data_size));
    
    printf("APK Size: %s\n", apk_size);
    printf("Data Size: %s\n", data_size);
    printf("UID/GID: %u/%u\n", package->uid, package->gid);
    
    printf("\nDirectories:\n");
    printf("  APK: %s\n", package->apk_path);
    printf("  Data: %s\n", package->data_dir);
    printf("  Native Libs: %s\n", package->native_lib_dir);
    
    printf("\nTimestamps:\n");
    printf("  Installed: %s", ctime(&package->installed_time));
    if (package->last_used_time > 0) {
        printf("  Last Used: %s", ctime(&package->last_used_time));
    }
    
    printf("\nPermissions:\n");
    printf("  Internet: %s\n", package->permissions.internet ? "✓" : "✗");
    printf("  Camera: %s\n", package->permissions.camera ? "✓" : "✗");
    printf("  Microphone: %s\n", package->permissions.microphone ? "✓" : "✗");
    printf("  Location: %s\n", package->permissions.location ? "✓" : "✗");
    printf("  Contacts: %s\n", package->permissions.contacts ? "✓" : "✗");
    printf("  Phone: %s\n", package->permissions.phone ? "✓" : "✗");
    printf("  SMS: %s\n", package->permissions.sms ? "✓" : "✗");
    printf("  Storage (Read): %s\n", package->permissions.read_external_storage ? "✓" : "✗");
    printf("  Storage (Write): %s\n", package->permissions.write_external_storage ? "✓" : "✗");
    
    if (verbose) {
        printf("\nSandbox Configuration:\n");
        printf("  Memory Limit: %u MB\n", package->sandbox_profile.memory_limit_mb);
        printf("  CPU Limit: %u%%\n", package->sandbox_profile.cpu_limit_percent);
        printf("  Network Quota: %u MB\n", package->sandbox_profile.network_quota_mb);
        printf("  Storage Quota: %u MB\n", package->sandbox_profile.storage_quota_mb);
        printf("  Network Access: %s\n", 
               package->sandbox_profile.network_access ? "Allowed" : "Denied");
        printf("  Filesystem Access: %s\n", 
               package->sandbox_profile.filesystem_access ? "Full" : "Restricted");
        printf("  Device Access: %s\n", 
               package->sandbox_profile.device_access ? "Allowed" : "Denied");
        printf("  IPC Access: %s\n", 
               package->sandbox_profile.ipc_access ? "Allowed" : "Denied");
    }
}

int main(int argc, char* argv[]) {
    int list_packages = 0;
    int list_processes = 0;
    int stop_app = 0;
    int force_stop = 0;
    int show_info = 0;
    int verbose = 0;
    int quiet = 0;
    const char* package_name = NULL;
    const char* activity_name = NULL;
    
    // Parse command line options
    static struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {"list", no_argument, 0, 'l'},
        {"processes", no_argument, 0, 'p'},
        {"stop", no_argument, 0, 's'},
        {"force-stop", no_argument, 0, 'f'},
        {"info", no_argument, 0, 'i'},
        {"verbose", no_argument, 0, 'v'},
        {"quiet", no_argument, 0, 'q'},
        {0, 0, 0, 0}
    };
    
    int c;
    while ((c = getopt_long(argc, argv, "hlpsfivq", long_options, NULL)) != -1) {
        switch (c) {
            case 'h':
                print_usage(argv[0]);
                return 0;
            case 'l':
                list_packages = 1;
                break;
            case 'p':
                list_processes = 1;
                break;
            case 's':
                stop_app = 1;
                break;
            case 'f':
                force_stop = 1;
                stop_app = 1;
                break;
            case 'i':
                show_info = 1;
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
    
    // Get package name and activity name if provided
    if (optind < argc) {
        package_name = argv[optind];
        if (optind + 1 < argc) {
            activity_name = argv[optind + 1];
        }
    }
    
    if (!quiet && !list_packages && !list_processes) {
        printf("Open Android OS Application Launcher\n");
        printf("====================================\n\n");
    }
    
    // Initialize ART integration
    if (oaos_art_init() != 0) {
        fprintf(stderr, "Error: Failed to connect to ART Integration service\n");
        fprintf(stderr, "Make sure the art_integration service is running\n");
        return 1;
    }
    
    int exit_code = 0;
    
    // List installed packages
    if (list_packages) {
        oaos_apk_package_t packages[100];
        int count = oaos_art_list_packages(packages, 100);
        
        if (count < 0) {
            fprintf(stderr, "Error: Failed to list packages (code: %d)\n", count);
            exit_code = 1;
        } else {
            print_package_list(packages, count, verbose);
        }
    }
    
    // List running processes
    if (list_processes) {
        oaos_android_process_t processes[200];
        int count = oaos_art_list_processes(processes, 200);
        
        if (count < 0) {
            fprintf(stderr, "Error: Failed to list processes (code: %d)\n", count);
            exit_code = 1;
        } else {
            print_process_list(processes, count, verbose);
        }
    }
    
    // Show package information
    if (show_info && package_name) {
        oaos_apk_package_t package;
        if (oaos_art_get_package_info(package_name, &package) == 0) {
            print_package_info(&package, verbose);
        } else {
            fprintf(stderr, "Error: Package not found: %s\n", package_name);
            exit_code = 1;
        }
    }
    
    // Stop application
    if (stop_app && package_name) {
        if (!quiet) {
            printf("%s application: %s\n", 
                   force_stop ? "Force stopping" : "Stopping", package_name);
        }
        
        int result = oaos_art_stop_app(package_name, force_stop);
        if (result != 0) {
            fprintf(stderr, "Error: Failed to stop application (code: %d)\n", result);
            exit_code = 1;
        } else if (!quiet) {
            printf("✅ Application stopped successfully\n");
        }
    }
    
    // Launch application
    if (!list_packages && !list_processes && !show_info && !stop_app && package_name) {
        // Check if package is installed
        if (oaos_art_is_package_installed(package_name) != 1) {
            fprintf(stderr, "Error: Package not installed: %s\n", package_name);
            fprintf(stderr, "Use 'apk_installer' to install the package first\n");
            oaos_art_cleanup();
            return 1;
        }
        
        // Use default activity if not specified
        if (!activity_name) {
            activity_name = "MainActivity";
        }
        
        if (!quiet) {
            printf("Launching Android application...\n");
            printf("Package: %s\n", package_name);
            printf("Activity: %s\n", activity_name);
            printf("\n");
        }
        
        pid_t pid;
        int result = oaos_art_launch_app(package_name, activity_name, &pid);
        
        if (result != 0) {
            fprintf(stderr, "Error: Failed to launch application (code: %d)\n", result);
            exit_code = 1;
        } else {
            if (!quiet) {
                printf("✅ Application launched successfully!\n");
                printf("Process ID: %d\n", pid);
                printf("Package: %s\n", package_name);
                printf("Activity: %s\n", activity_name);
                
                printf("\nTo monitor the application:\n");
                printf("  %s --processes\n", argv[0]);
                printf("\nTo stop the application:\n");
                printf("  %s --stop %s\n", argv[0], package_name);
            }
        }
    }
    
    // Show usage if no action was specified
    if (!list_packages && !list_processes && !show_info && !stop_app && !package_name) {
        print_usage(argv[0]);
        exit_code = 1;
    }
    
    // Cleanup
    oaos_art_cleanup();
    
    return exit_code;
}