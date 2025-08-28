#ifndef OAOS_REACT_NATIVE_INTEGRATION_H
#define OAOS_REACT_NATIVE_INTEGRATION_H

#include "native_api.h"

#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
typedef struct react_native_runtime react_native_runtime_t;
typedef struct react_native_bridge react_native_bridge_t;

// React Native configuration
typedef struct {
    char bundle_path[256];
    char assets_path[256];
    bool enable_dev_support;
    bool enable_hot_reload;
    char dev_server_host[128];
    uint16_t dev_server_port;
    bool enable_hermes;
    bool enable_flipper;
} react_native_config_t;

// JavaScript value types
typedef enum {
    RN_VALUE_UNDEFINED,
    RN_VALUE_NULL,
    RN_VALUE_BOOLEAN,
    RN_VALUE_NUMBER,
    RN_VALUE_STRING,
    RN_VALUE_OBJECT,
    RN_VALUE_ARRAY,
    RN_VALUE_FUNCTION
} react_native_value_type_t;

// JavaScript value structure
typedef struct {
    react_native_value_type_t type;
    union {
        bool boolean_value;
        double number_value;
        char* string_value;
        void* object_value;
    } data;
} react_native_value_t;

// Native module callback types
typedef react_native_value_t (*react_native_method_callback_t)(const react_native_value_t* args, size_t arg_count, void* user_data);
typedef void (*react_native_promise_resolve_t)(const react_native_value_t* value, void* user_data);
typedef void (*react_native_promise_reject_t)(const char* error_code, const char* error_message, void* user_data);

// React Native runtime management
native_api_result_t react_native_runtime_init(const react_native_config_t* config, react_native_runtime_t** runtime);
void react_native_runtime_cleanup(react_native_runtime_t* runtime);
native_api_result_t react_native_runtime_start(react_native_runtime_t* runtime);
native_api_result_t react_native_runtime_stop(react_native_runtime_t* runtime);

// Bridge management
native_api_result_t react_native_create_bridge(react_native_runtime_t* runtime, react_native_bridge_t** bridge);
void react_native_destroy_bridge(react_native_bridge_t* bridge);

// Native module registration
native_api_result_t react_native_register_module(react_native_bridge_t* bridge,
                                                 const char* module_name,
                                                 void* module_instance);
native_api_result_t react_native_register_method(react_native_bridge_t* bridge,
                                                 const char* module_name,
                                                 const char* method_name,
                                                 react_native_method_callback_t callback,
                                                 void* user_data);

// JavaScript execution
native_api_result_t react_native_evaluate_javascript(react_native_bridge_t* bridge,
                                                     const char* script,
                                                     react_native_value_t* result);
native_api_result_t react_native_call_function(react_native_bridge_t* bridge,
                                               const char* module_name,
                                               const char* method_name,
                                               const react_native_value_t* args,
                                               size_t arg_count,
                                               react_native_value_t* result);

// Event emission
native_api_result_t react_native_emit_event(react_native_bridge_t* bridge,
                                            const char* event_name,
                                            const react_native_value_t* event_data);

// Promise handling
native_api_result_t react_native_create_promise(react_native_bridge_t* bridge,
                                                react_native_promise_resolve_t resolve_callback,
                                                react_native_promise_reject_t reject_callback,
                                                void* user_data,
                                                void** promise_handle);
native_api_result_t react_native_resolve_promise(void* promise_handle, const react_native_value_t* value);
native_api_result_t react_native_reject_promise(void* promise_handle, const char* error_code, const char* error_message);

// Value manipulation
react_native_value_t react_native_create_undefined(void);
react_native_value_t react_native_create_null(void);
react_native_value_t react_native_create_boolean(bool value);
react_native_value_t react_native_create_number(double value);
react_native_value_t react_native_create_string(const char* value);
react_native_value_t react_native_create_object(void);
react_native_value_t react_native_create_array(size_t length);
void react_native_release_value(react_native_value_t* value);

// Object manipulation
native_api_result_t react_native_object_set_property(react_native_value_t* object,
                                                     const char* key,
                                                     const react_native_value_t* value);
native_api_result_t react_native_object_get_property(const react_native_value_t* object,
                                                     const char* key,
                                                     react_native_value_t* value);
native_api_result_t react_native_array_set_element(react_native_value_t* array,
                                                   size_t index,
                                                   const react_native_value_t* value);
native_api_result_t react_native_array_get_element(const react_native_value_t* array,
                                                   size_t index,
                                                   react_native_value_t* value);

// OAOS system integration
native_api_result_t react_native_setup_oaos_modules(react_native_bridge_t* bridge);
native_api_result_t react_native_register_hal_module(react_native_bridge_t* bridge);
native_api_result_t react_native_register_privacy_module(react_native_bridge_t* bridge);
native_api_result_t react_native_register_security_module(react_native_bridge_t* bridge);
native_api_result_t react_native_register_ui_framework_module(react_native_bridge_t* bridge);
native_api_result_t react_native_register_webview_module(react_native_bridge_t* bridge);

// Development tools
native_api_result_t react_native_enable_dev_menu(react_native_runtime_t* runtime, bool enable);
native_api_result_t react_native_reload_bundle(react_native_runtime_t* runtime);
native_api_result_t react_native_enable_remote_debugging(react_native_runtime_t* runtime, bool enable);

#ifdef __cplusplus
}
#endif

#endif // OAOS_REACT_NATIVE_INTEGRATION_H