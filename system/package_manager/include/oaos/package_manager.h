#ifndef OAOS_PACKAGE_MANAGER_H
#define OAOS_PACKAGE_MANAGER_H

#include <stdint.h>
#include <stdbool.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

// Package information structures
typedef struct {
    char* package_name;
    char* version_name;
    int version_code;
    char* label;
    char* description;
    char* icon_path;
    uint64_t size;
    time_t install_time;
    time_t update_time;
    bool system_app;
    bool enabled;
} oaos_package_info_t;

typedef struct {
    char* permission;
    char* description;
    int protection_level;
    bool granted;
} oaos_permission_t;

typedef struct {
    char* name;
    char* url;
    char* public_key;
    bool enabled;
    bool trusted;
    int priority;
} oaos_app_store_t;

typedef struct {
    char* signature_hash;
    char* issuer;
    char* subject;
    time_t valid_from;
    time_t valid_to;
    bool is_valid;
    bool is_trusted;
} oaos_signature_info_t;

typedef struct {
    char* apk_path;
    oaos_package_info_t package_info;
    oaos_permission_t* permissions;
    int permission_count;
    oaos_signature_info_t signature;
    bool is_update;
    bool requires_permissions;
} oaos_install_info_t;

// Installation progress callback
typedef void (*oaos_install_progress_callback_t)(const char* package_name, 
                                                 int progress_percent, 
                                                 const char* status_message,
                                                 void* user_data);

// Package manager API
int oaos_package_manager_init(void);
void oaos_package_manager_cleanup(void);
bool oaos_package_manager_is_available(void);

// Package installation and removal
int oaos_package_install(const char* apk_path, 
                         oaos_install_progress_callback_t callback,
                         void* user_data);
int oaos_package_install_from_store(const char* package_name, 
                                    const char* store_name,
                                    oaos_install_progress_callback_t callback,
                                    void* user_data);
int oaos_package_uninstall(const char* package_name);
int oaos_package_update(const char* package_name);
int oaos_package_update_all(oaos_install_progress_callback_t callback,
                            void* user_data);

// Package information
int oaos_package_get_info(const char* package_name, oaos_package_info_t** info);
int oaos_package_list_installed(oaos_package_info_t** packages, int* count);
int oaos_package_list_available(const char* store_name, 
                                oaos_package_info_t** packages, int* count);
int oaos_package_search(const char* query, const char* store_name,
                        oaos_package_info_t** packages, int* count);

// APK parsing and analysis
int oaos_apk_parse(const char* apk_path, oaos_install_info_t** install_info);
int oaos_apk_verify_signature(const char* apk_path, oaos_signature_info_t** signature);
int oaos_apk_get_permissions(const char* apk_path, 
                             oaos_permission_t** permissions, int* count);

// App store management
int oaos_store_add(const oaos_app_store_t* store);
int oaos_store_remove(const char* store_name);
int oaos_store_list(oaos_app_store_t** stores, int* count);
int oaos_store_update_catalog(const char* store_name);
int oaos_store_set_enabled(const char* store_name, bool enabled);

// Package state management
int oaos_package_enable(const char* package_name);
int oaos_package_disable(const char* package_name);
bool oaos_package_is_installed(const char* package_name);
bool oaos_package_is_enabled(const char* package_name);
bool oaos_package_is_system(const char* package_name);

// Sideloading and security
int oaos_sideload_enable(bool enable);
bool oaos_sideload_is_enabled(void);
int oaos_sideload_install(const char* apk_path, bool force_install,
                          oaos_install_progress_callback_t callback,
                          void* user_data);
int oaos_package_verify_integrity(const char* package_name);

// Automatic updates
int oaos_auto_update_set_enabled(bool enabled);
bool oaos_auto_update_is_enabled(void);
int oaos_auto_update_set_schedule(const char* schedule); // cron format
int oaos_auto_update_check_now(void);

// Backup and restore
int oaos_package_backup(const char* package_name, const char* backup_path);
int oaos_package_restore(const char* backup_path, bool restore_data);
int oaos_package_export_list(const char* export_path);
int oaos_package_import_list(const char* import_path);

// Statistics and monitoring
typedef struct {
    int total_packages;
    int system_packages;
    int user_packages;
    int enabled_packages;
    int disabled_packages;
    uint64_t total_size;
    int pending_updates;
} oaos_package_stats_t;

int oaos_package_get_stats(oaos_package_stats_t* stats);
int oaos_package_get_usage_stats(const char* package_name, 
                                 uint64_t* data_usage, 
                                 uint64_t* storage_usage,
                                 time_t* last_used);

// Memory management helpers
void oaos_package_info_free(oaos_package_info_t* info);
void oaos_package_list_free(oaos_package_info_t* packages, int count);
void oaos_permission_list_free(oaos_permission_t* permissions, int count);
void oaos_store_list_free(oaos_app_store_t* stores, int count);
void oaos_install_info_free(oaos_install_info_t* info);
void oaos_signature_info_free(oaos_signature_info_t* signature);

// Error codes
#define OAOS_PKG_SUCCESS                0
#define OAOS_PKG_ERROR_INIT            -1
#define OAOS_PKG_ERROR_INVALID_APK     -2
#define OAOS_PKG_ERROR_SIGNATURE       -3
#define OAOS_PKG_ERROR_PERMISSIONS     -4
#define OAOS_PKG_ERROR_STORAGE         -5
#define OAOS_PKG_ERROR_NETWORK         -6
#define OAOS_PKG_ERROR_NOT_FOUND       -7
#define OAOS_PKG_ERROR_ALREADY_INSTALLED -8
#define OAOS_PKG_ERROR_SYSTEM_APP      -9
#define OAOS_PKG_ERROR_SIDELOAD_DISABLED -10
#define OAOS_PKG_ERROR_STORE_UNAVAILABLE -11
#define OAOS_PKG_ERROR_INVALID_PARAM   -12

// Installation flags
#define OAOS_INSTALL_FLAG_REPLACE_EXISTING  0x01
#define OAOS_INSTALL_FLAG_ALLOW_DOWNGRADE   0x02
#define OAOS_INSTALL_FLAG_GRANT_PERMISSIONS 0x04
#define OAOS_INSTALL_FLAG_SKIP_VERIFICATION 0x08

#ifdef __cplusplus
}
#endif

#endif // OAOS_PACKAGE_MANAGER_H