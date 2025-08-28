#ifndef OAOS_WEBVIEW_H
#define OAOS_WEBVIEW_H

#include "native_api.h"

#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
typedef struct webview_engine webview_engine_t;
typedef struct webview_instance webview_instance_t;

// WebView configuration
typedef struct {
    bool javascript_enabled;
    bool local_storage_enabled;
    bool cookies_enabled;
    bool images_enabled;
    bool plugins_enabled;
    bool privacy_mode;
    char user_agent[512];
    char cache_directory[256];
    uint32_t cache_size_mb;
} webview_config_t;

// WebView events
typedef enum {
    WEBVIEW_EVENT_PAGE_STARTED,
    WEBVIEW_EVENT_PAGE_FINISHED,
    WEBVIEW_EVENT_PAGE_ERROR,
    WEBVIEW_EVENT_RESOURCE_LOAD_ERROR,
    WEBVIEW_EVENT_JAVASCRIPT_ALERT,
    WEBVIEW_EVENT_JAVASCRIPT_CONFIRM,
    WEBVIEW_EVENT_DOWNLOAD_START,
    WEBVIEW_EVENT_PERMISSION_REQUEST
} webview_event_type_t;

// WebView event data
typedef struct {
    webview_event_type_t type;
    webview_instance_t* instance;
    char url[1024];
    char message[512];
    int error_code;
    void* extra_data;
} webview_event_t;

// WebView callback types
typedef void (*webview_event_callback_t)(const webview_event_t* event, void* user_data);
typedef bool (*webview_javascript_callback_t)(webview_instance_t* instance, const char* script_result, void* user_data);

// WebView engine management
native_api_result_t webview_engine_init(const webview_config_t* config, webview_engine_t** engine);
void webview_engine_cleanup(webview_engine_t* engine);
native_api_result_t webview_engine_set_config(webview_engine_t* engine, const webview_config_t* config);

// WebView instance management
native_api_result_t webview_create_instance(webview_engine_t* engine, 
                                           uint32_t width, 
                                           uint32_t height,
                                           webview_instance_t** instance);
void webview_destroy_instance(webview_instance_t* instance);
native_api_result_t webview_resize(webview_instance_t* instance, uint32_t width, uint32_t height);

// Navigation
native_api_result_t webview_load_url(webview_instance_t* instance, const char* url);
native_api_result_t webview_load_html(webview_instance_t* instance, const char* html, const char* base_url);
native_api_result_t webview_reload(webview_instance_t* instance);
native_api_result_t webview_go_back(webview_instance_t* instance);
native_api_result_t webview_go_forward(webview_instance_t* instance);
native_api_result_t webview_stop_loading(webview_instance_t* instance);

// JavaScript execution
native_api_result_t webview_execute_javascript(webview_instance_t* instance, 
                                              const char* script,
                                              webview_javascript_callback_t callback,
                                              void* user_data);

// Event handling
native_api_result_t webview_set_event_callback(webview_instance_t* instance,
                                               webview_event_callback_t callback,
                                               void* user_data);

// WebView state
native_api_result_t webview_can_go_back(webview_instance_t* instance, bool* can_go_back);
native_api_result_t webview_can_go_forward(webview_instance_t* instance, bool* can_go_forward);
native_api_result_t webview_is_loading(webview_instance_t* instance, bool* is_loading);
native_api_result_t webview_get_url(webview_instance_t* instance, char* url_buffer, size_t buffer_size);
native_api_result_t webview_get_title(webview_instance_t* instance, char* title_buffer, size_t buffer_size);

// Privacy and security
native_api_result_t webview_clear_cache(webview_instance_t* instance);
native_api_result_t webview_clear_cookies(webview_instance_t* instance);
native_api_result_t webview_clear_history(webview_instance_t* instance);
native_api_result_t webview_set_privacy_mode(webview_instance_t* instance, bool enabled);

// Content blocking
native_api_result_t webview_add_content_filter(webview_instance_t* instance, const char* filter_rule);
native_api_result_t webview_remove_content_filter(webview_instance_t* instance, const char* filter_rule);
native_api_result_t webview_clear_content_filters(webview_instance_t* instance);

// Download management
native_api_result_t webview_set_download_directory(webview_instance_t* instance, const char* directory);
native_api_result_t webview_get_download_directory(webview_instance_t* instance, char* directory_buffer, size_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif // OAOS_WEBVIEW_H