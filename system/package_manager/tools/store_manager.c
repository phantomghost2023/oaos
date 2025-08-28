#include "oaos/package_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>

void print_usage(const char* program_name) {
    printf("Usage: %s [OPTIONS] COMMAND [ARGS]\n", program_name);
    printf("OAOS App Store Manager - Manage application repositories\n\n");
    
    printf("Commands:\n");
    printf("  list                         List configured app stores\n");
    printf("  add <name> <url> [key]       Add new app store\n");
    printf("  remove <name>                Remove app store\n");
    printf("  enable <name>                Enable app store\n");
    printf("  disable <name>               Disable app store\n");
    printf("  update <name>                Update store catalog\n");
    printf("  update-all                   Update all store catalogs\n");
    printf("  search <query> [store]       Search packages in store\n");
    printf("  available [store]            List available packages\n");
    
    printf("\nOptions:\n");
    printf("  -h, --help                   Show this help message\n");
    printf("  -v, --verbose                Enable verbose output\n");
    printf("  --trusted                    Mark store as trusted (for add command)\n");
    printf("  --priority <n>               Set store priority (for add command)\n");
}

int cmd_list(bool verbose) {
    oaos_app_store_t* stores = NULL;
    int count = 0;
    
    int result = oaos_store_list(&stores, &count);
    if (result != OAOS_PKG_SUCCESS) {
        printf("Error: Failed to list stores (%d)\n", result);
        return 1;
    }
    
    if (count == 0) {
        printf("No app stores configured\n");
        return 0;
    }
    
    printf("Configured app stores (%d):\n", count);
    
    if (verbose) {
        for (int i = 0; i < count; i++) {
            printf("\n%d. %s\n", i + 1, stores[i].name);
            printf("   URL: %s\n", stores[i].url);
            printf("   Status: %s\n", stores[i].enabled ? "Enabled" : "Disabled");
            printf("   Trusted: %s\n", stores[i].trusted ? "Yes" : "No");
            printf("   Priority: %d\n", stores[i].priority);
            if (stores[i].public_key) {
                printf("   Public Key: %s\n", stores[i].public_key);
            }
        }
    } else {
        printf("%-20s %-50s %-10s %-8s %s\n", 
               "Name", "URL", "Status", "Trusted", "Priority");
        printf("%-20s %-50s %-10s %-8s %s\n", 
               "----", "---", "------", "-------", "--------");
        
        for (int i = 0; i < count; i++) {
            printf("%-20s %-50s %-10s %-8s %d\n",
                   stores[i].name,
                   stores[i].url,
                   stores[i].enabled ? "Enabled" : "Disabled",
                   stores[i].trusted ? "Yes" : "No",
                   stores[i].priority);
        }
    }
    
    oaos_store_list_free(stores, count);
    return 0;
}

int cmd_add(const char* name, const char* url, const char* public_key, 
            bool trusted, int priority) {
    oaos_app_store_t store = {
        .name = (char*)name,
        .url = (char*)url,
        .public_key = (char*)public_key,
        .enabled = true,
        .trusted = trusted,
        .priority = priority
    };
    
    int result = oaos_store_add(&store);
    
    switch (result) {
        case OAOS_PKG_SUCCESS:
            printf("App store '%s' added successfully\n", name);
            return 0;
        case OAOS_PKG_ERROR_STORAGE:
            printf("Error: Maximum number of stores reached\n");
            return 1;
        default:
            printf("Error: Failed to add store (%d)\n", result);
            return 1;
    }
}

int cmd_remove(const char* name) {
    int result = oaos_store_remove(name);
    
    switch (result) {
        case OAOS_PKG_SUCCESS:
            printf("App store '%s' removed successfully\n", name);
            return 0;
        case OAOS_PKG_ERROR_NOT_FOUND:
            printf("Error: Store '%s' not found\n", name);
            return 1;
        default:
            printf("Error: Failed to remove store (%d)\n", result);
            return 1;
    }
}

int cmd_enable(const char* name) {
    int result = oaos_store_set_enabled(name, true);
    
    switch (result) {
        case OAOS_PKG_SUCCESS:
            printf("App store '%s' enabled\n", name);
            return 0;
        case OAOS_PKG_ERROR_NOT_FOUND:
            printf("Error: Store '%s' not found\n", name);
            return 1;
        default:
            printf("Error: Failed to enable store (%d)\n", result);
            return 1;
    }
}

int cmd_disable(const char* name) {
    int result = oaos_store_set_enabled(name, false);
    
    switch (result) {
        case OAOS_PKG_SUCCESS:
            printf("App store '%s' disabled\n", name);
            return 0;
        case OAOS_PKG_ERROR_NOT_FOUND:
            printf("Error: Store '%s' not found\n", name);
            return 1;
        default:
            printf("Error: Failed to disable store (%d)\n", result);
            return 1;
    }
}

int cmd_update(const char* name) {
    printf("Updating catalog for store '%s'...\n", name);
    
    int result = oaos_store_update_catalog(name);
    
    switch (result) {
        case OAOS_PKG_SUCCESS:
            printf("Catalog updated successfully\n");
            return 0;
        case OAOS_PKG_ERROR_NOT_FOUND:
            printf("Error: Store '%s' not found\n", name);
            return 1;
        case OAOS_PKG_ERROR_STORE_UNAVAILABLE:
            printf("Error: Store is disabled or unavailable\n");
            return 1;
        case OAOS_PKG_ERROR_NETWORK:
            printf("Error: Network error during update\n");
            return 1;
        default:
            printf("Error: Failed to update catalog (%d)\n", result);
            return 1;
    }
}

int cmd_update_all(void) {
    oaos_app_store_t* stores = NULL;
    int count = 0;
    
    int result = oaos_store_list(&stores, &count);
    if (result != OAOS_PKG_SUCCESS) {
        printf("Error: Failed to list stores (%d)\n", result);
        return 1;
    }
    
    if (count == 0) {
        printf("No app stores configured\n");
        return 0;
    }
    
    printf("Updating catalogs for %d stores...\n", count);
    
    int success_count = 0;
    int error_count = 0;
    
    for (int i = 0; i < count; i++) {
        if (!stores[i].enabled) {
            printf("Skipping disabled store: %s\n", stores[i].name);
            continue;
        }
        
        printf("Updating %s...\n", stores[i].name);
        result = oaos_store_update_catalog(stores[i].name);
        
        if (result == OAOS_PKG_SUCCESS) {
            printf("  Success\n");
            success_count++;
        } else {
            printf("  Failed (%d)\n", result);
            error_count++;
        }
    }
    
    printf("\nUpdate complete: %d successful, %d failed\n", success_count, error_count);
    
    oaos_store_list_free(stores, count);
    return (error_count > 0) ? 1 : 0;
}

int cmd_search(const char* query, const char* store_name) {
    if (!store_name) {
        store_name = "F-Droid"; // Default store
    }
    
    printf("Searching for '%s' in %s...\n", query, store_name);
    
    oaos_package_info_t* packages = NULL;
    int count = 0;
    
    int result = oaos_package_search(query, store_name, &packages, &count);
    
    switch (result) {
        case OAOS_PKG_SUCCESS:
            break;
        case OAOS_PKG_ERROR_NOT_FOUND:
            printf("Error: Store '%s' not found\n", store_name);
            return 1;
        case OAOS_PKG_ERROR_STORE_UNAVAILABLE:
            printf("Error: Store is disabled or unavailable\n");
            return 1;
        case OAOS_PKG_ERROR_NETWORK:
            printf("Error: Network error during search\n");
            return 1;
        default:
            printf("Error: Search failed (%d)\n", result);
            return 1;
    }
    
    if (count == 0) {
        printf("No packages found matching '%s'\n", query);
        return 0;
    }
    
    printf("\nFound %d packages:\n", count);
    printf("%-30s %-15s %-10s %s\n", "Package Name", "Version", "Size", "Description");
    printf("%-30s %-15s %-10s %s\n", "------------", "-------", "----", "-----------");
    
    for (int i = 0; i < count; i++) {
        char size_str[32];
        if (packages[i].size > 1024 * 1024) {
            snprintf(size_str, sizeof(size_str), "%.1f MB", packages[i].size / (1024.0 * 1024.0));
        } else if (packages[i].size > 1024) {
            snprintf(size_str, sizeof(size_str), "%.1f KB", packages[i].size / 1024.0);
        } else {
            snprintf(size_str, sizeof(size_str), "%lu B", packages[i].size);
        }
        
        printf("%-30s %-15s %-10s %s\n",
               packages[i].package_name ? packages[i].package_name : "N/A",
               packages[i].version_name ? packages[i].version_name : "N/A",
               size_str,
               packages[i].description ? packages[i].description : "No description");
    }
    
    oaos_package_list_free(packages, count);
    return 0;
}

int cmd_available(const char* store_name) {
    if (!store_name) {
        store_name = "F-Droid"; // Default store
    }
    
    printf("Listing available packages from %s...\n", store_name);
    
    oaos_package_info_t* packages = NULL;
    int count = 0;
    
    int result = oaos_package_list_available(store_name, &packages, &count);
    
    switch (result) {
        case OAOS_PKG_SUCCESS:
            break;
        case OAOS_PKG_ERROR_NOT_FOUND:
            printf("Error: Store '%s' not found\n", store_name);
            return 1;
        case OAOS_PKG_ERROR_STORE_UNAVAILABLE:
            printf("Error: Store is disabled or unavailable\n");
            return 1;
        case OAOS_PKG_ERROR_NETWORK:
            printf("Error: Network error while fetching catalog\n");
            return 1;
        default:
            printf("Error: Failed to list packages (%d)\n", result);
            return 1;
    }
    
    if (count == 0) {
        printf("No packages available from %s\n", store_name);
        return 0;
    }
    
    printf("\nAvailable packages (%d):\n", count);
    printf("%-30s %-15s %-10s %s\n", "Package Name", "Version", "Size", "Description");
    printf("%-30s %-15s %-10s %s\n", "------------", "-------", "----", "-----------");
    
    for (int i = 0; i < count; i++) {
        char size_str[32];
        if (packages[i].size > 1024 * 1024) {
            snprintf(size_str, sizeof(size_str), "%.1f MB", packages[i].size / (1024.0 * 1024.0));
        } else if (packages[i].size > 1024) {
            snprintf(size_str, sizeof(size_str), "%.1f KB", packages[i].size / 1024.0);
        } else {
            snprintf(size_str, sizeof(size_str), "%lu B", packages[i].size);
        }
        
        printf("%-30s %-15s %-10s %s\n",
               packages[i].package_name ? packages[i].package_name : "N/A",
               packages[i].version_name ? packages[i].version_name : "N/A",
               size_str,
               packages[i].description ? packages[i].description : "No description");
    }
    
    oaos_package_list_free(packages, count);
    return 0;
}

int main(int argc, char* argv[]) {
    static struct option long_options[] = {
        {"help", no_argument, 0, 'h'},
        {"verbose", no_argument, 0, 'v'},
        {"trusted", no_argument, 0, 1001},
        {"priority", required_argument, 0, 1002},
        {0, 0, 0, 0}
    };
    
    int c;
    bool verbose = false;
    bool trusted = false;
    int priority = 10; // Default priority
    
    while ((c = getopt_long(argc, argv, "hv", long_options, NULL)) != -1) {
        switch (c) {
            case 'h':
                print_usage(argv[0]);
                return 0;
            case 'v':
                verbose = true;
                break;
            case 1001:
                trusted = true;
                break;
            case 1002:
                priority = atoi(optarg);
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
    
    // Parse command
    const char* command = argv[optind];
    int exit_code = 0;
    
    if (strcmp(command, "list") == 0) {
        exit_code = cmd_list(verbose);
    } else if (strcmp(command, "add") == 0) {
        if (optind + 2 >= argc) {
            printf("Error: Store name and URL required\n");
            exit_code = 1;
        } else {
            const char* name = argv[optind + 1];
            const char* url = argv[optind + 2];
            const char* public_key = (optind + 3 < argc) ? argv[optind + 3] : NULL;
            exit_code = cmd_add(name, url, public_key, trusted, priority);
        }
    } else if (strcmp(command, "remove") == 0) {
        if (optind + 1 >= argc) {
            printf("Error: Store name required\n");
            exit_code = 1;
        } else {
            exit_code = cmd_remove(argv[optind + 1]);
        }
    } else if (strcmp(command, "enable") == 0) {
        if (optind + 1 >= argc) {
            printf("Error: Store name required\n");
            exit_code = 1;
        } else {
            exit_code = cmd_enable(argv[optind + 1]);
        }
    } else if (strcmp(command, "disable") == 0) {
        if (optind + 1 >= argc) {
            printf("Error: Store name required\n");
            exit_code = 1;
        } else {
            exit_code = cmd_disable(argv[optind + 1]);
        }
    } else if (strcmp(command, "update") == 0) {
        if (optind + 1 >= argc) {
            printf("Error: Store name required\n");
            exit_code = 1;
        } else {
            exit_code = cmd_update(argv[optind + 1]);
        }
    } else if (strcmp(command, "update-all") == 0) {
        exit_code = cmd_update_all();
    } else if (strcmp(command, "search") == 0) {
        if (optind + 1 >= argc) {
            printf("Error: Search query required\n");
            exit_code = 1;
        } else {
            const char* query = argv[optind + 1];
            const char* store = (optind + 2 < argc) ? argv[optind + 2] : NULL;
            exit_code = cmd_search(query, store);
        }
    } else if (strcmp(command, "available") == 0) {
        const char* store = (optind + 1 < argc) ? argv[optind + 1] : NULL;
        exit_code = cmd_available(store);
    } else {
        printf("Error: Unknown command '%s'\n", command);
        print_usage(argv[0]);
        exit_code = 1;
    }
    
    // Cleanup
    oaos_package_manager_cleanup();
    
    return exit_code;
}