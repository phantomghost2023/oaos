#include "oaos/package_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <errno.h>
#include <libgen.h>
#include <openssl/sha.h>
#include <openssl/x509.h>
#include <openssl/pem.h>
#include <zip.h>

#define MAX_PACKAGES 1000
#define MAX_STORES 10
#define PACKAGE_DB_PATH "/var/lib/oaos/packages.db"
#define PACKAGE_INSTALL_DIR "/data/app"
#define SYSTEM_PACKAGE_DIR "/system/app"
#define STORE_CACHE_DIR "/var/cache/oaos/stores"

// Internal structures
typedef struct {
    oaos_package_info_t info;
    char* apk_path;
    bool is_installed;
} package_entry_t;

typedef struct {
    oaos_app_store_t store;
    char* cache_path;
    time_t last_update;
} store_entry_t;

// Global state
static bool g_package_manager_initialized = false;
static pthread_mutex_t g_package_mutex = PTHREAD_MUTEX_INITIALIZER;
static package_entry_t g_packages[MAX_PACKAGES];
static int g_package_count = 0;
static store_entry_t g_stores[MAX_STORES];
static int g_store_count = 0;
static bool g_sideload_enabled = false;
static bool g_auto_update_enabled = false;

// Forward declarations
static int load_package_database(void);
static int save_package_database(void);
static int scan_installed_packages(void);
static int parse_apk_manifest(const char* apk_path, oaos_install_info_t* info);
static int verify_apk_signature(const char* apk_path, oaos_signature_info_t* signature);
static int install_apk_internal(const char* apk_path, const char* package_name,
                                oaos_install_progress_callback_t callback, void* user_data);
static int download_from_store(const char* package_name, const char* store_name, 
                               char** downloaded_path);
static bool is_system_package(const char* package_name);
static int create_directories(void);

int oaos_package_manager_init(void) {
    pthread_mutex_lock(&g_package_mutex);
    
    if (g_package_manager_initialized) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_SUCCESS;
    }
    
    // Create necessary directories
    if (create_directories() != 0) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_INIT;
    }
    
    // Initialize package and store arrays
    memset(g_packages, 0, sizeof(g_packages));
    memset(g_stores, 0, sizeof(g_stores));
    g_package_count = 0;
    g_store_count = 0;
    
    // Load package database
    if (load_package_database() != 0) {
        printf("Warning: Could not load package database, creating new one\n");
    }
    
    // Scan for installed packages
    if (scan_installed_packages() != 0) {
        printf("Warning: Could not scan installed packages\n");
    }
    
    // Add default app stores
    oaos_app_store_t fdroid_store = {
        .name = strdup("F-Droid"),
        .url = strdup("https://f-droid.org/repo"),
        .public_key = strdup("fdroid_public_key"),
        .enabled = true,
        .trusted = true,
        .priority = 1
    };
    oaos_store_add(&fdroid_store);
    
    oaos_app_store_t aurora_store = {
        .name = strdup("Aurora Store"),
        .url = strdup("https://auroraoss.com/repo"),
        .public_key = strdup("aurora_public_key"),
        .enabled = true,
        .trusted = true,
        .priority = 2
    };
    oaos_store_add(&aurora_store);
    
    g_package_manager_initialized = true;
    pthread_mutex_unlock(&g_package_mutex);
    
    printf("Package manager initialized successfully\n");
    return OAOS_PKG_SUCCESS;
}

void oaos_package_manager_cleanup(void) {
    pthread_mutex_lock(&g_package_mutex);
    
    if (!g_package_manager_initialized) {
        pthread_mutex_unlock(&g_package_mutex);
        return;
    }
    
    // Save package database
    save_package_database();
    
    // Free package entries
    for (int i = 0; i < g_package_count; i++) {
        oaos_package_info_free(&g_packages[i].info);
        free(g_packages[i].apk_path);
    }
    
    // Free store entries
    for (int i = 0; i < g_store_count; i++) {
        free(g_stores[i].store.name);
        free(g_stores[i].store.url);
        free(g_stores[i].store.public_key);
        free(g_stores[i].cache_path);
    }
    
    g_package_count = 0;
    g_store_count = 0;
    g_package_manager_initialized = false;
    
    pthread_mutex_unlock(&g_package_mutex);
    printf("Package manager cleaned up\n");
}

bool oaos_package_manager_is_available(void) {
    return g_package_manager_initialized;
}

// Package installation
int oaos_package_install(const char* apk_path, 
                         oaos_install_progress_callback_t callback,
                         void* user_data) {
    if (!apk_path) {
        return OAOS_PKG_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_package_mutex);
    
    // Parse APK to get package information
    oaos_install_info_t* install_info = NULL;
    int result = oaos_apk_parse(apk_path, &install_info);
    if (result != OAOS_PKG_SUCCESS || !install_info) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_INVALID_APK;
    }
    
    // Check if package is already installed
    bool already_installed = oaos_package_is_installed(install_info->package_info.package_name);
    if (already_installed && !install_info->is_update) {
        oaos_install_info_free(install_info);
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_ALREADY_INSTALLED;
    }
    
    // Verify signature
    if (!install_info->signature.is_valid) {
        oaos_install_info_free(install_info);
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_SIGNATURE;
    }
    
    // Install the package
    result = install_apk_internal(apk_path, install_info->package_info.package_name,
                                  callback, user_data);
    
    oaos_install_info_free(install_info);
    pthread_mutex_unlock(&g_package_mutex);
    
    return result;
}

int oaos_package_install_from_store(const char* package_name, 
                                    const char* store_name,
                                    oaos_install_progress_callback_t callback,
                                    void* user_data) {
    if (!package_name || !store_name) {
        return OAOS_PKG_ERROR_INVALID_PARAM;
    }
    
    // Download package from store
    char* downloaded_path = NULL;
    int result = download_from_store(package_name, store_name, &downloaded_path);
    if (result != OAOS_PKG_SUCCESS) {
        return result;
    }
    
    // Install downloaded package
    result = oaos_package_install(downloaded_path, callback, user_data);
    
    // Clean up downloaded file
    unlink(downloaded_path);
    free(downloaded_path);
    
    return result;
}

int oaos_package_uninstall(const char* package_name) {
    if (!package_name) {
        return OAOS_PKG_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_package_mutex);
    
    // Check if package is installed
    if (!oaos_package_is_installed(package_name)) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_NOT_FOUND;
    }
    
    // Check if it's a system package
    if (is_system_package(package_name)) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_SYSTEM_APP;
    }
    
    // Find package entry
    int package_index = -1;
    for (int i = 0; i < g_package_count; i++) {
        if (strcmp(g_packages[i].info.package_name, package_name) == 0) {
            package_index = i;
            break;
        }
    }
    
    if (package_index == -1) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_NOT_FOUND;
    }
    
    // Remove APK file
    if (g_packages[package_index].apk_path) {
        unlink(g_packages[package_index].apk_path);
    }
    
    // Remove data directory
    char data_dir[512];
    snprintf(data_dir, sizeof(data_dir), "/data/data/%s", package_name);
    // In a real implementation, we'd recursively remove the directory
    rmdir(data_dir);
    
    // Remove from package list
    oaos_package_info_free(&g_packages[package_index].info);
    free(g_packages[package_index].apk_path);
    
    // Shift remaining packages
    for (int i = package_index; i < g_package_count - 1; i++) {
        g_packages[i] = g_packages[i + 1];
    }
    g_package_count--;
    
    // Save database
    save_package_database();
    
    pthread_mutex_unlock(&g_package_mutex);
    
    printf("Package %s uninstalled successfully\n", package_name);
    return OAOS_PKG_SUCCESS;
}

// APK parsing and analysis
int oaos_apk_parse(const char* apk_path, oaos_install_info_t** install_info) {
    if (!apk_path || !install_info) {
        return OAOS_PKG_ERROR_INVALID_PARAM;
    }
    
    // Check if file exists
    struct stat st;
    if (stat(apk_path, &st) != 0) {
        return OAOS_PKG_ERROR_NOT_FOUND;
    }
    
    // Allocate install info structure
    *install_info = calloc(1, sizeof(oaos_install_info_t));
    if (!*install_info) {
        return OAOS_PKG_ERROR_INIT;
    }
    
    (*install_info)->apk_path = strdup(apk_path);
    
    // Parse APK manifest
    int result = parse_apk_manifest(apk_path, *install_info);
    if (result != OAOS_PKG_SUCCESS) {
        oaos_install_info_free(*install_info);
        *install_info = NULL;
        return result;
    }
    
    // Verify signature
    result = verify_apk_signature(apk_path, &(*install_info)->signature);
    if (result != OAOS_PKG_SUCCESS) {
        printf("Warning: Could not verify APK signature\n");
        // Continue anyway, but mark as unverified
        (*install_info)->signature.is_valid = false;
    }
    
    // Check if this is an update
    (*install_info)->is_update = oaos_package_is_installed((*install_info)->package_info.package_name);
    
    return OAOS_PKG_SUCCESS;
}

int oaos_apk_verify_signature(const char* apk_path, oaos_signature_info_t** signature) {
    if (!apk_path || !signature) {
        return OAOS_PKG_ERROR_INVALID_PARAM;
    }
    
    *signature = calloc(1, sizeof(oaos_signature_info_t));
    if (!*signature) {
        return OAOS_PKG_ERROR_INIT;
    }
    
    return verify_apk_signature(apk_path, *signature);
}

// Package information
int oaos_package_get_info(const char* package_name, oaos_package_info_t** info) {
    if (!package_name || !info) {
        return OAOS_PKG_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_package_mutex);
    
    for (int i = 0; i < g_package_count; i++) {
        if (strcmp(g_packages[i].info.package_name, package_name) == 0) {
            *info = calloc(1, sizeof(oaos_package_info_t));
            if (*info) {
                // Copy package info
                (*info)->package_name = strdup(g_packages[i].info.package_name);
                (*info)->version_name = strdup(g_packages[i].info.version_name);
                (*info)->version_code = g_packages[i].info.version_code;
                (*info)->label = strdup(g_packages[i].info.label);
                (*info)->description = strdup(g_packages[i].info.description);
                (*info)->icon_path = strdup(g_packages[i].info.icon_path);
                (*info)->size = g_packages[i].info.size;
                (*info)->install_time = g_packages[i].info.install_time;
                (*info)->update_time = g_packages[i].info.update_time;
                (*info)->system_app = g_packages[i].info.system_app;
                (*info)->enabled = g_packages[i].info.enabled;
            }
            pthread_mutex_unlock(&g_package_mutex);
            return OAOS_PKG_SUCCESS;
        }
    }
    
    pthread_mutex_unlock(&g_package_mutex);
    return OAOS_PKG_ERROR_NOT_FOUND;
}

int oaos_package_list_installed(oaos_package_info_t** packages, int* count) {
    if (!packages || !count) {
        return OAOS_PKG_ERROR_INVALID_PARAM;
    }
    
    pthread_mutex_lock(&g_package_mutex);
    
    *count = g_package_count;
    if (g_package_count == 0) {
        *packages = NULL;
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_SUCCESS;
    }
    
    *packages = calloc(g_package_count, sizeof(oaos_package_info_t));
    if (!*packages) {
        pthread_mutex_unlock(&g_package_mutex);
        return OAOS_PKG_ERROR_INIT;
    }
    
    for (int i = 0; i < g_package_count; i++) {
        (*packages)[i].package_name = strdup(g_packages[i].info.package_name);
        (*packages)[i].version_name = strdup(g_packages[i].info.version_name);
        (*packages)[i].version_code = g_packages[i].info.version_code;
        (*packages)[i].label = strdup(g_packages[i].info.label);
        (*packages)[i].description = strdup(g_packages[i].info.description);
        (*packages)[i].icon_path = strdup(g_packages[i].info.icon_path);
        (*packages)[i].size = g_packages[i].info.size;
        (*packages)[i].install_time = g_packages[i].info.install_time;
        (*packages)[i].update_time = g_packages[i].info.update_time;
        (*packages)[i].system_app = g_packages[i].info.system_app;
        (*packages)[i].enabled = g_packages[i].info.enabled;
    }
    
    pthread_mutex_unlock(&g_package_mutex);
    return OAOS_PKG_SUCCESS;
}

// Package state management
bool oaos_package_is_installed(const char* package_name) {
    if (!package_name) {
        return false;
    }
    
    for (int i = 0; i < g_package_count; i++) {
        if (strcmp(g_packages[i].info.package_name, package_name) == 0) {
            return g_packages[i].is_installed;
        }
    }
    
    return false;
}

bool oaos_package_is_enabled(const char* package_name) {
    if (!package_name) {
        return false;
    }
    
    for (int i = 0; i < g_package_count; i++) {
        if (strcmp(g_packages[i].info.package_name, package_name) == 0) {
            return g_packages[i].info.enabled;
        }
    }
    
    return false;
}

bool oaos_package_is_system(const char* package_name) {
    return is_system_package(package_name);
}

// Sideloading
int oaos_sideload_enable(bool enable) {
    pthread_mutex_lock(&g_package_mutex);
    g_sideload_enabled = enable;
    pthread_mutex_unlock(&g_package_mutex);
    
    printf("Sideloading %s\n", enable ? "enabled" : "disabled");
    return OAOS_PKG_SUCCESS;
}

bool oaos_sideload_is_enabled(void) {
    return g_sideload_enabled;
}

int oaos_sideload_install(const char* apk_path, bool force_install,
                          oaos_install_progress_callback_t callback,
                          void* user_data) {
    if (!g_sideload_enabled && !force_install) {
        return OAOS_PKG_ERROR_SIDELOAD_DISABLED;
    }
    
    // Show security warning for sideloaded apps
    printf("WARNING: Installing app from unknown source. This may pose security risks.\n");
    
    return oaos_package_install(apk_path, callback, user_data);
}

// Memory management helpers
void oaos_package_info_free(oaos_package_info_t* info) {
    if (info) {
        free(info->package_name);
        free(info->version_name);
        free(info->label);
        free(info->description);
        free(info->icon_path);
        memset(info, 0, sizeof(oaos_package_info_t));
    }
}

void oaos_package_list_free(oaos_package_info_t* packages, int count) {
    if (packages) {
        for (int i = 0; i < count; i++) {
            oaos_package_info_free(&packages[i]);
        }
        free(packages);
    }
}

void oaos_install_info_free(oaos_install_info_t* info) {
    if (info) {
        free(info->apk_path);
        oaos_package_info_free(&info->package_info);
        if (info->permissions) {
            oaos_permission_list_free(info->permissions, info->permission_count);
        }
        oaos_signature_info_free(&info->signature);
        free(info);
    }
}

void oaos_signature_info_free(oaos_signature_info_t* signature) {
    if (signature) {
        free(signature->signature_hash);
        free(signature->issuer);
        free(signature->subject);
        memset(signature, 0, sizeof(oaos_signature_info_t));
    }
}

void oaos_permission_list_free(oaos_permission_t* permissions, int count) {
    if (permissions) {
        for (int i = 0; i < count; i++) {
            free(permissions[i].permission);
            free(permissions[i].description);
        }
        free(permissions);
    }
}

// Helper functions
static int create_directories(void) {
    // Create package installation directory
    if (mkdir(PACKAGE_INSTALL_DIR, 0755) != 0 && errno != EEXIST) {
        return -1;
    }
    
    // Create store cache directory
    if (mkdir(STORE_CACHE_DIR, 0755) != 0 && errno != EEXIST) {
        return -1;
    }
    
    // Create database directory
    char* db_dir = strdup(PACKAGE_DB_PATH);
    char* dir = dirname(db_dir);
    if (mkdir(dir, 0755) != 0 && errno != EEXIST) {
        free(db_dir);
        return -1;
    }
    free(db_dir);
    
    return 0;
}

static int load_package_database(void) {
    // In a real implementation, this would load from SQLite or similar
    // For now, we'll simulate loading
    printf("Loading package database from %s\n", PACKAGE_DB_PATH);
    return 0;
}

static int save_package_database(void) {
    // In a real implementation, this would save to SQLite or similar
    printf("Saving package database to %s\n", PACKAGE_DB_PATH);
    return 0;
}

static int scan_installed_packages(void) {
    // Scan system packages
    DIR* system_dir = opendir(SYSTEM_PACKAGE_DIR);
    if (system_dir) {
        struct dirent* entry;
        while ((entry = readdir(system_dir)) != NULL) {
            if (entry->d_type == DT_REG && strstr(entry->d_name, ".apk")) {
                // Add system package (simplified)
                if (g_package_count < MAX_PACKAGES) {
                    g_packages[g_package_count].info.package_name = strdup(entry->d_name);
                    g_packages[g_package_count].info.system_app = true;
                    g_packages[g_package_count].info.enabled = true;
                    g_packages[g_package_count].is_installed = true;
                    g_package_count++;
                }
            }
        }
        closedir(system_dir);
    }
    
    // Scan user packages
    DIR* user_dir = opendir(PACKAGE_INSTALL_DIR);
    if (user_dir) {
        struct dirent* entry;
        while ((entry = readdir(user_dir)) != NULL) {
            if (entry->d_type == DT_REG && strstr(entry->d_name, ".apk")) {
                // Add user package (simplified)
                if (g_package_count < MAX_PACKAGES) {
                    g_packages[g_package_count].info.package_name = strdup(entry->d_name);
                    g_packages[g_package_count].info.system_app = false;
                    g_packages[g_package_count].info.enabled = true;
                    g_packages[g_package_count].is_installed = true;
                    g_package_count++;
                }
            }
        }
        closedir(user_dir);
    }
    
    return 0;
}

static int parse_apk_manifest(const char* apk_path, oaos_install_info_t* info) {
    // In a real implementation, this would parse AndroidManifest.xml from the APK
    // For now, we'll simulate parsing
    
    // Extract package name from filename (simplified)
    char* filename = basename((char*)apk_path);
    char* package_name = strdup(filename);
    char* dot = strrchr(package_name, '.');
    if (dot) *dot = '\0';
    
    info->package_info.package_name = package_name;
    info->package_info.version_name = strdup("1.0.0");
    info->package_info.version_code = 1;
    info->package_info.label = strdup("Test Application");
    info->package_info.description = strdup("A test application");
    info->package_info.size = 1024 * 1024; // 1MB
    info->package_info.install_time = time(NULL);
    info->package_info.system_app = false;
    info->package_info.enabled = true;
    
    return OAOS_PKG_SUCCESS;
}

static int verify_apk_signature(const char* apk_path, oaos_signature_info_t* signature) {
    // In a real implementation, this would verify the APK signature
    // For now, we'll simulate verification
    
    signature->signature_hash = strdup("sha256:abcdef123456");
    signature->issuer = strdup("CN=Test Developer");
    signature->subject = strdup("CN=Test App");
    signature->valid_from = time(NULL) - 86400; // Yesterday
    signature->valid_to = time(NULL) + 365 * 86400; // One year from now
    signature->is_valid = true;
    signature->is_trusted = false; // Not in trusted store
    
    return OAOS_PKG_SUCCESS;
}

static int install_apk_internal(const char* apk_path, const char* package_name,
                                oaos_install_progress_callback_t callback, void* user_data) {
    // Simulate installation progress
    if (callback) {
        callback(package_name, 0, "Starting installation", user_data);
        callback(package_name, 25, "Extracting APK", user_data);
        callback(package_name, 50, "Installing files", user_data);
        callback(package_name, 75, "Updating database", user_data);
        callback(package_name, 100, "Installation complete", user_data);
    }
    
    // Copy APK to installation directory
    char dest_path[512];
    snprintf(dest_path, sizeof(dest_path), "%s/%s.apk", PACKAGE_INSTALL_DIR, package_name);
    
    // In a real implementation, we'd copy the file
    printf("Installing %s to %s\n", apk_path, dest_path);
    
    // Add to package list if not already present
    bool found = false;
    for (int i = 0; i < g_package_count; i++) {
        if (strcmp(g_packages[i].info.package_name, package_name) == 0) {
            found = true;
            g_packages[i].info.update_time = time(NULL);
            break;
        }
    }
    
    if (!found && g_package_count < MAX_PACKAGES) {
        g_packages[g_package_count].info.package_name = strdup(package_name);
        g_packages[g_package_count].info.version_name = strdup("1.0.0");
        g_packages[g_package_count].info.version_code = 1;
        g_packages[g_package_count].info.install_time = time(NULL);
        g_packages[g_package_count].info.system_app = false;
        g_packages[g_package_count].info.enabled = true;
        g_packages[g_package_count].apk_path = strdup(dest_path);
        g_packages[g_package_count].is_installed = true;
        g_package_count++;
    }
    
    save_package_database();
    
    return OAOS_PKG_SUCCESS;
}

static int download_from_store(const char* package_name, const char* store_name, 
                               char** downloaded_path) {
    // In a real implementation, this would download from the app store
    // For now, we'll simulate download
    
    char temp_path[512];
    snprintf(temp_path, sizeof(temp_path), "/tmp/%s.apk", package_name);
    
    printf("Downloading %s from %s to %s\n", package_name, store_name, temp_path);
    
    // Create empty file to simulate download
    FILE* f = fopen(temp_path, "w");
    if (f) {
        fclose(f);
        *downloaded_path = strdup(temp_path);
        return OAOS_PKG_SUCCESS;
    }
    
    return OAOS_PKG_ERROR_NETWORK;
}

static bool is_system_package(const char* package_name) {
    // Check if package is in system directory
    char system_path[512];
    snprintf(system_path, sizeof(system_path), "%s/%s.apk", SYSTEM_PACKAGE_DIR, package_name);
    
    struct stat st;
    return (stat(system_path, &st) == 0);
}