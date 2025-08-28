#ifndef OAOS_SYSTEM_SERVICES_H
#define OAOS_SYSTEM_SERVICES_H

#include "native_api.h"

#ifdef __cplusplus
extern "C" {
#endif

// HAL Service API
typedef struct {
    uint32_t sensor_id;
    float x, y, z;
    uint64_t timestamp;
} hal_sensor_data_t;

typedef struct {
    uint32_t width, height;
    uint32_t format;
    void* buffer;
} hal_camera_frame_t;

typedef struct {
    uint32_t sample_rate;
    uint32_t channels;
    uint32_t format;
    void* buffer;
    size_t buffer_size;
} hal_audio_data_t;

// HAL API functions
native_api_result_t hal_get_sensor_list(native_service_handle_t* handle, uint32_t* sensor_ids, size_t* count);
native_api_result_t hal_enable_sensor(native_service_handle_t* handle, uint32_t sensor_id, bool enable);
native_api_result_t hal_read_sensor_data(native_service_handle_t* handle, uint32_t sensor_id, hal_sensor_data_t* data);
native_api_result_t hal_camera_start_preview(native_service_handle_t* handle, uint32_t camera_id);
native_api_result_t hal_camera_stop_preview(native_service_handle_t* handle, uint32_t camera_id);
native_api_result_t hal_camera_capture_frame(native_service_handle_t* handle, uint32_t camera_id, hal_camera_frame_t* frame);
native_api_result_t hal_audio_start_recording(native_service_handle_t* handle);
native_api_result_t hal_audio_stop_recording(native_service_handle_t* handle);
native_api_result_t hal_audio_read_data(native_service_handle_t* handle, hal_audio_data_t* data);

// Privacy Service API
typedef struct {
    char app_name[256];
    char permission[128];
    bool granted;
    uint64_t timestamp;
} privacy_permission_t;

typedef struct {
    char app_name[256];
    char data_type[128];
    uint64_t access_count;
    uint64_t last_access;
} privacy_access_log_t;

native_api_result_t privacy_check_permission(native_service_handle_t* handle, const char* app_name, const char* permission, bool* granted);
native_api_result_t privacy_request_permission(native_service_handle_t* handle, const char* app_name, const char* permission);
native_api_result_t privacy_get_permissions(native_service_handle_t* handle, const char* app_name, privacy_permission_t* permissions, size_t* count);
native_api_result_t privacy_get_access_log(native_service_handle_t* handle, const char* app_name, privacy_access_log_t* logs, size_t* count);
native_api_result_t privacy_clear_data(native_service_handle_t* handle, const char* app_name, const char* data_type);

// Security Service API
typedef struct {
    char threat_type[128];
    char description[512];
    uint32_t severity; // 1-10
    uint64_t timestamp;
} security_threat_t;

typedef struct {
    char app_name[256];
    char signature[512];
    bool verified;
    uint64_t scan_time;
} security_scan_result_t;

native_api_result_t security_scan_app(native_service_handle_t* handle, const char* app_path, security_scan_result_t* result);
native_api_result_t security_get_threats(native_service_handle_t* handle, security_threat_t* threats, size_t* count);
native_api_result_t security_enable_protection(native_service_handle_t* handle, const char* protection_type, bool enable);
native_api_result_t security_get_system_status(native_service_handle_t* handle, char* status_buffer, size_t buffer_size);

// Update Service API
typedef struct {
    char version[64];
    char description[512];
    uint64_t size;
    char download_url[512];
    bool security_update;
} update_info_t;

typedef struct {
    uint32_t progress; // 0-100
    char status[128];
    uint64_t bytes_downloaded;
    uint64_t total_bytes;
} update_progress_t;

native_api_result_t update_check_for_updates(native_service_handle_t* handle, update_info_t* update_info, bool* available);
native_api_result_t update_download_update(native_service_handle_t* handle, const char* version);
native_api_result_t update_install_update(native_service_handle_t* handle, const char* version);
native_api_result_t update_get_progress(native_service_handle_t* handle, update_progress_t* progress);
native_api_result_t update_rollback(native_service_handle_t* handle, const char* version);

// Package Manager Service API
typedef struct {
    char package_name[256];
    char version[64];
    char description[512];
    uint64_t size;
    bool installed;
    bool system_app;
} package_info_t;

typedef struct {
    uint32_t progress; // 0-100
    char status[128];
    uint64_t bytes_processed;
    uint64_t total_bytes;
} package_operation_progress_t;

native_api_result_t package_install(native_service_handle_t* handle, const char* package_path);
native_api_result_t package_uninstall(native_service_handle_t* handle, const char* package_name);
native_api_result_t package_get_installed(native_service_handle_t* handle, package_info_t* packages, size_t* count);
native_api_result_t package_get_info(native_service_handle_t* handle, const char* package_name, package_info_t* info);
native_api_result_t package_get_operation_progress(native_service_handle_t* handle, package_operation_progress_t* progress);

#ifdef __cplusplus
}
#endif

#endif // OAOS_SYSTEM_SERVICES_H