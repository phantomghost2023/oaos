#ifndef OAOS_NATIVE_API_H
#define OAOS_NATIVE_API_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
typedef struct native_api_context native_api_context_t;
typedef struct native_service_handle native_service_handle_t;

// API result codes
typedef enum {
    NATIVE_API_SUCCESS = 0,
    NATIVE_API_ERROR_INVALID_PARAM = -1,
    NATIVE_API_ERROR_NOT_INITIALIZED = -2,
    NATIVE_API_ERROR_SERVICE_UNAVAILABLE = -3,
    NATIVE_API_ERROR_PERMISSION_DENIED = -4,
    NATIVE_API_ERROR_TIMEOUT = -5,
    NATIVE_API_ERROR_OUT_OF_MEMORY = -6,
    NATIVE_API_ERROR_UNKNOWN = -100
} native_api_result_t;

// Service types
typedef enum {
    NATIVE_SERVICE_HAL,
    NATIVE_SERVICE_PRIVACY,
    NATIVE_SERVICE_SECURITY,
    NATIVE_SERVICE_UPDATE,
    NATIVE_SERVICE_PACKAGE_MANAGER,
    NATIVE_SERVICE_UI_FRAMEWORK
} native_service_type_t;

// Callback types
typedef void (*native_api_callback_t)(native_api_result_t result, void* data, void* user_data);
typedef void (*native_service_event_callback_t)(native_service_type_t service, const char* event, void* data, void* user_data);

// Core API functions
native_api_result_t native_api_init(void);
void native_api_cleanup(void);
native_api_context_t* native_api_create_context(void);
void native_api_destroy_context(native_api_context_t* context);

// Service management
native_api_result_t native_api_connect_service(native_api_context_t* context, 
                                               native_service_type_t service_type,
                                               native_service_handle_t** handle);
void native_api_disconnect_service(native_service_handle_t* handle);
native_api_result_t native_api_call_service(native_service_handle_t* handle,
                                            const char* method,
                                            const void* params,
                                            size_t params_size,
                                            void* result,
                                            size_t result_size);

// Async service calls
native_api_result_t native_api_call_service_async(native_service_handle_t* handle,
                                                  const char* method,
                                                  const void* params,
                                                  size_t params_size,
                                                  native_api_callback_t callback,
                                                  void* user_data);

// Event handling
native_api_result_t native_api_register_event_handler(native_api_context_t* context,
                                                      native_service_type_t service_type,
                                                      const char* event_name,
                                                      native_service_event_callback_t callback,
                                                      void* user_data);
native_api_result_t native_api_unregister_event_handler(native_api_context_t* context,
                                                        native_service_type_t service_type,
                                                        const char* event_name);

// Utility functions
const char* native_api_get_error_string(native_api_result_t result);
native_api_result_t native_api_get_service_info(native_service_type_t service_type,
                                                char* info_buffer,
                                                size_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif // OAOS_NATIVE_API_H