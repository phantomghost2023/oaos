#include "oaos/native_api.h"
#include "oaos/system_services.h"
#include "oaos/webview.h"
#include "oaos/flutter_integration.h"
#include "oaos/developer_sdk.h"
#include <iostream>
#include <cassert>
#include <cstring>

// Simple test framework
#define TEST(name) void test_##name()
#define RUN_TEST(name) do { \
    std::cout << "Running " #name "... "; \
    test_##name(); \
    std::cout << "PASSED" << std::endl; \
} while(0)

#define ASSERT_TRUE(condition) assert(condition)
#define ASSERT_FALSE(condition) assert(!(condition))
#define ASSERT_EQ(expected, actual) assert((expected) == (actual))
#define ASSERT_NE(expected, actual) assert((expected) != (actual))
#define ASSERT_NOT_NULL(ptr) assert((ptr) != nullptr)
#define ASSERT_NULL(ptr) assert((ptr) == nullptr)

TEST(native_api_initialization) {
    // Test API initialization
    ASSERT_EQ(NATIVE_API_SUCCESS, native_api_init());
    native_api_cleanup();
}

TEST(context_management) {
    ASSERT_EQ(NATIVE_API_SUCCESS, native_api_init());
    
    // Test context creation
    native_api_context_t* context = native_api_create_context();
    ASSERT_NOT_NULL(context);
    
    // Test context destruction
    native_api_destroy_context(context);
    
    native_api_cleanup();
}

TEST(service_connection) {
    ASSERT_EQ(NATIVE_API_SUCCESS, native_api_init());
    
    native_api_context_t* context = native_api_create_context();
    ASSERT_NOT_NULL(context);
    
    // Test service connection
    native_service_handle_t* handle = nullptr;
    native_api_result_t result = native_api_connect_service(context, NATIVE_SERVICE_HAL, &handle);
    ASSERT_EQ(NATIVE_API_SUCCESS, result);
    ASSERT_NOT_NULL(handle);
    
    // Test service disconnection
    native_api_disconnect_service(handle);
    
    native_api_destroy_context(context);
    native_api_cleanup();
}

TEST(service_method_calls) {
    ASSERT_EQ(NATIVE_API_SUCCESS, native_api_init());
    
    native_api_context_t* context = native_api_create_context();
    ASSERT_NOT_NULL(context);
    
    native_service_handle_t* handle = nullptr;
    ASSERT_EQ(NATIVE_API_SUCCESS, native_api_connect_service(context, NATIVE_SERVICE_HAL, &handle));
    
    // Test synchronous method call
    native_api_result_t result = native_api_call_service(handle, "test_method", nullptr, 0, nullptr, 0);
    ASSERT_EQ(NATIVE_API_SUCCESS, result);
    
    native_api_disconnect_service(handle);
    native_api_destroy_context(context);
    native_api_cleanup();
}

TEST(error_handling) {
    // Test with invalid parameters
    ASSERT_EQ(NATIVE_API_ERROR_INVALID_PARAM, native_api_connect_service(nullptr, NATIVE_SERVICE_HAL, nullptr));
    
    // Test error string retrieval
    const char* error_str = native_api_get_error_string(NATIVE_API_ERROR_INVALID_PARAM);
    ASSERT_NOT_NULL(error_str);
    ASSERT_TRUE(strlen(error_str) > 0);
}

TEST(service_info) {
    char info_buffer[256];
    native_api_result_t result = native_api_get_service_info(NATIVE_SERVICE_HAL, info_buffer, sizeof(info_buffer));
    ASSERT_EQ(NATIVE_API_SUCCESS, result);
    ASSERT_TRUE(strlen(info_buffer) > 0);
}

TEST(webview_engine) {
    // Test WebView engine initialization
    webview_config_t config = {};
    config.javascript_enabled = true;
    strcpy(config.user_agent, "Test Agent");
    
    webview_engine_t* engine = nullptr;
    ASSERT_EQ(NATIVE_API_SUCCESS, webview_engine_init(&config, &engine));
    ASSERT_NOT_NULL(engine);
    
    // Test WebView instance creation
    webview_instance_t* instance = nullptr;
    ASSERT_EQ(NATIVE_API_SUCCESS, webview_create_instance(engine, 800, 600, &instance));
    ASSERT_NOT_NULL(instance);
    
    // Test basic operations
    ASSERT_EQ(NATIVE_API_SUCCESS, webview_load_html(instance, "<html><body>Test</body></html>", nullptr));
    
    bool is_loading = false;
    ASSERT_EQ(NATIVE_API_SUCCESS, webview_is_loading(instance, &is_loading));
    
    webview_destroy_instance(instance);
    webview_engine_cleanup(engine);
}

TEST(flutter_engine) {
    // Test Flutter engine initialization
    flutter_config_t config = {};
    strcpy(config.assets_path, "/test/assets");
    config.enable_impeller = true;
    
    flutter_engine_t* engine = nullptr;
    ASSERT_EQ(NATIVE_API_SUCCESS, flutter_engine_init(&config, &engine));
    ASSERT_NOT_NULL(engine);
    
    // Test Flutter view creation
    flutter_view_t* view = nullptr;
    ASSERT_EQ(NATIVE_API_SUCCESS, flutter_create_view(engine, 800, 600, &view));
    ASSERT_NOT_NULL(view);
    
    // Test basic operations
    ASSERT_EQ(NATIVE_API_SUCCESS, flutter_view_resize(view, 1024, 768));
    
    flutter_destroy_view(view);
    flutter_engine_cleanup(engine);
}

TEST(developer_sdk) {
    // Test SDK initialization
    sdk_config_t config = {};
    strcpy(config.sdk_path, "/tmp/test-sdk");
    config.enable_debugging = true;
    
    sdk_context_t* context = nullptr;
    ASSERT_EQ(NATIVE_API_SUCCESS, sdk_init(&config, &context));
    ASSERT_NOT_NULL(context);
    
    // Test template listing
    sdk_project_template_t templates[10];
    size_t template_count = 10;
    ASSERT_EQ(NATIVE_API_SUCCESS, sdk_get_available_templates(context, templates, &template_count));
    ASSERT_TRUE(template_count > 0);
    
    // Test project creation
    sdk_project_t* project = nullptr;
    ASSERT_EQ(NATIVE_API_SUCCESS, sdk_create_project(context, "test", "/tmp/test-project", 
                                                    SDK_PROJECT_NATIVE_CPP, "native-cpp-basic", &project));
    ASSERT_NOT_NULL(project);
    
    sdk_close_project(project);
    sdk_cleanup(context);
}

TEST(hal_service_api) {
    ASSERT_EQ(NATIVE_API_SUCCESS, native_api_init());
    
    native_api_context_t* context = native_api_create_context();
    native_service_handle_t* handle = nullptr;
    ASSERT_EQ(NATIVE_API_SUCCESS, native_api_connect_service(context, NATIVE_SERVICE_HAL, &handle));
    
    // Test HAL-specific functions
    uint32_t sensor_ids[10];
    size_t sensor_count = 10;
    native_api_result_t result = hal_get_sensor_list(handle, sensor_ids, &sensor_count);
    ASSERT_EQ(NATIVE_API_SUCCESS, result);
    
    native_api_disconnect_service(handle);
    native_api_destroy_context(context);
    native_api_cleanup();
}

TEST(privacy_service_api) {
    ASSERT_EQ(NATIVE_API_SUCCESS, native_api_init());
    
    native_api_context_t* context = native_api_create_context();
    native_service_handle_t* handle = nullptr;
    ASSERT_EQ(NATIVE_API_SUCCESS, native_api_connect_service(context, NATIVE_SERVICE_PRIVACY, &handle));
    
    // Test privacy-specific functions
    bool granted = false;
    native_api_result_t result = privacy_check_permission(handle, "test_app", "camera", &granted);
    ASSERT_EQ(NATIVE_API_SUCCESS, result);
    
    native_api_disconnect_service(handle);
    native_api_destroy_context(context);
    native_api_cleanup();
}

int main() {
    std::cout << "Running OAOS Native API Tests" << std::endl;
    
    try {
        RUN_TEST(native_api_initialization);
        RUN_TEST(context_management);
        RUN_TEST(service_connection);
        RUN_TEST(service_method_calls);
        RUN_TEST(error_handling);
        RUN_TEST(service_info);
        RUN_TEST(webview_engine);
        RUN_TEST(flutter_engine);
        RUN_TEST(developer_sdk);
        RUN_TEST(hal_service_api);
        RUN_TEST(privacy_service_api);
        
        std::cout << "\nAll tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Test failed with unknown exception" << std::endl;
        return 1;
    }
}