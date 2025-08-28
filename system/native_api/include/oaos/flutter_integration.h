#ifndef OAOS_FLUTTER_INTEGRATION_H
#define OAOS_FLUTTER_INTEGRATION_H

#include "native_api.h"

#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
typedef struct flutter_engine flutter_engine_t;
typedef struct flutter_view flutter_view_t;

// Flutter configuration
typedef struct {
    char assets_path[256];
    char icu_data_path[256];
    char kernel_blob_path[256];
    char app_snapshot_path[256];
    bool enable_software_rendering;
    bool enable_impeller;
    uint32_t window_width;
    uint32_t window_height;
} flutter_config_t;

// Flutter message types
typedef enum {
    FLUTTER_MESSAGE_METHOD_CALL,
    FLUTTER_MESSAGE_METHOD_RESULT,
    FLUTTER_MESSAGE_METHOD_ERROR,
    FLUTTER_MESSAGE_PLATFORM_MESSAGE
} flutter_message_type_t;

// Flutter message structure
typedef struct {
    flutter_message_type_t type;
    char channel[128];
    char method[128];
    void* data;
    size_t data_size;
    int64_t message_id;
} flutter_message_t;

// Flutter callback types
typedef void (*flutter_message_callback_t)(const flutter_message_t* message, void* user_data);
typedef void (*flutter_platform_message_callback_t)(const char* channel, const void* message, size_t message_size, void* user_data);

// Flutter engine management
native_api_result_t flutter_engine_init(const flutter_config_t* config, flutter_engine_t** engine);
void flutter_engine_cleanup(flutter_engine_t* engine);
native_api_result_t flutter_engine_run(flutter_engine_t* engine);
native_api_result_t flutter_engine_shutdown(flutter_engine_t* engine);

// Flutter view management
native_api_result_t flutter_create_view(flutter_engine_t* engine, 
                                        uint32_t width, 
                                        uint32_t height,
                                        flutter_view_t** view);
void flutter_destroy_view(flutter_view_t* view);
native_api_result_t flutter_view_resize(flutter_view_t* view, uint32_t width, uint32_t height);
native_api_result_t flutter_view_render(flutter_view_t* view);

// Platform channels
native_api_result_t flutter_register_method_channel(flutter_engine_t* engine,
                                                    const char* channel_name,
                                                    flutter_message_callback_t callback,
                                                    void* user_data);
native_api_result_t flutter_unregister_method_channel(flutter_engine_t* engine,
                                                      const char* channel_name);
native_api_result_t flutter_send_method_call(flutter_engine_t* engine,
                                             const char* channel_name,
                                             const char* method,
                                             const void* arguments,
                                             size_t arguments_size);
native_api_result_t flutter_send_method_result(flutter_engine_t* engine,
                                               int64_t message_id,
                                               const void* result,
                                               size_t result_size);
native_api_result_t flutter_send_method_error(flutter_engine_t* engine,
                                              int64_t message_id,
                                              const char* error_code,
                                              const char* error_message);

// Platform messages
native_api_result_t flutter_register_platform_message_handler(flutter_engine_t* engine,
                                                              const char* channel_name,
                                                              flutter_platform_message_callback_t callback,
                                                              void* user_data);
native_api_result_t flutter_send_platform_message(flutter_engine_t* engine,
                                                  const char* channel_name,
                                                  const void* message,
                                                  size_t message_size);

// Input handling
native_api_result_t flutter_send_pointer_event(flutter_view_t* view,
                                               int32_t device_id,
                                               int32_t pointer_id,
                                               int32_t action,
                                               double x,
                                               double y);
native_api_result_t flutter_send_key_event(flutter_view_t* view,
                                           int32_t key_code,
                                           int32_t scan_code,
                                           int32_t action,
                                           int32_t modifiers);

// Texture management
native_api_result_t flutter_register_external_texture(flutter_engine_t* engine,
                                                      int64_t texture_id,
                                                      void* texture_data);
native_api_result_t flutter_unregister_external_texture(flutter_engine_t* engine,
                                                        int64_t texture_id);
native_api_result_t flutter_mark_external_texture_frame_available(flutter_engine_t* engine,
                                                                 int64_t texture_id);

// Plugin management
native_api_result_t flutter_register_plugin(flutter_engine_t* engine,
                                            const char* plugin_name,
                                            void* plugin_registrar);

// OAOS system integration
native_api_result_t flutter_setup_oaos_channels(flutter_engine_t* engine);
native_api_result_t flutter_register_hal_channel(flutter_engine_t* engine);
native_api_result_t flutter_register_privacy_channel(flutter_engine_t* engine);
native_api_result_t flutter_register_security_channel(flutter_engine_t* engine);
native_api_result_t flutter_register_ui_framework_channel(flutter_engine_t* engine);

#ifdef __cplusplus
}
#endif

#endif // OAOS_FLUTTER_INTEGRATION_H