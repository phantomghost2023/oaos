#include "oaos/native_api.h"
#include "oaos/system_services.h"
#include "oaos/webview.h"
#include "oaos/flutter_integration.h"
#include "oaos/developer_sdk.h"
#include <iostream>
#include <thread>
#include <chrono>

void test_system_services() {
    std::cout << "\n=== Testing System Services ===" << std::endl;
    
    // Create API context
    native_api_context_t* context = native_api_create_context();
    if (!context) {
        std::cerr << "Failed to create API context" << std::endl;
        return;
    }
    
    // Test HAL service
    native_service_handle_t* hal_handle = nullptr;
    if (native_api_connect_service(context, NATIVE_SERVICE_HAL, &hal_handle) == NATIVE_API_SUCCESS) {
        std::cout << "Connected to HAL service" << std::endl;
        
        // Test sensor list
        uint32_t sensor_ids[10];
        size_t sensor_count = 10;
        if (hal_get_sensor_list(hal_handle, sensor_ids, &sensor_count) == NATIVE_API_SUCCESS) {
            std::cout << "Found " << sensor_count << " sensors" << std::endl;
        }
        
        native_api_disconnect_service(hal_handle);
    }
    
    // Test Privacy service
    native_service_handle_t* privacy_handle = nullptr;
    if (native_api_connect_service(context, NATIVE_SERVICE_PRIVACY, &privacy_handle) == NATIVE_API_SUCCESS) {
        std::cout << "Connected to Privacy service" << std::endl;
        
        // Test permission check
        bool granted = false;
        if (privacy_check_permission(privacy_handle, "test_app", "camera", &granted) == NATIVE_API_SUCCESS) {
            std::cout << "Camera permission: " << (granted ? "granted" : "denied") << std::endl;
        }
        
        native_api_disconnect_service(privacy_handle);
    }
    
    native_api_destroy_context(context);
}

void test_webview() {
    std::cout << "\n=== Testing WebView Engine ===" << std::endl;
    
    // Initialize WebView engine
    webview_config_t config = {};
    config.javascript_enabled = true;
    config.privacy_mode = false;
    strcpy(config.user_agent, "OAOS Native API Demo");
    
    webview_engine_t* engine = nullptr;
    if (webview_engine_init(&config, &engine) != NATIVE_API_SUCCESS) {
        std::cerr << "Failed to initialize WebView engine" << std::endl;
        return;
    }
    
    // Create WebView instance
    webview_instance_t* instance = nullptr;
    if (webview_create_instance(engine, 800, 600, &instance) == NATIVE_API_SUCCESS) {
        std::cout << "Created WebView instance" << std::endl;
        
        // Load a test page
        if (webview_load_html(instance, "<html><body><h1>Hello OAOS!</h1></body></html>", nullptr) == NATIVE_API_SUCCESS) {
            std::cout << "Loaded HTML content" << std::endl;
        }
        
        // Test JavaScript execution
        webview_execute_javascript(instance, "console.log('Hello from JavaScript!');", nullptr, nullptr);
        
        webview_destroy_instance(instance);
    }
    
    webview_engine_cleanup(engine);
}

void test_flutter_integration() {
    std::cout << "\n=== Testing Flutter Integration ===" << std::endl;
    
    // Initialize Flutter engine
    flutter_config_t config = {};
    strcpy(config.assets_path, "/data/flutter/assets");
    config.enable_impeller = true;
    config.window_width = 800;
    config.window_height = 600;
    
    flutter_engine_t* engine = nullptr;
    if (flutter_engine_init(&config, &engine) != NATIVE_API_SUCCESS) {
        std::cerr << "Failed to initialize Flutter engine" << std::endl;
        return;
    }
    
    // Setup OAOS channels
    if (flutter_setup_oaos_channels(engine) == NATIVE_API_SUCCESS) {
        std::cout << "Set up OAOS Flutter channels" << std::endl;
    }
    
    // Create Flutter view
    flutter_view_t* view = nullptr;
    if (flutter_create_view(engine, 800, 600, &view) == NATIVE_API_SUCCESS) {
        std::cout << "Created Flutter view" << std::endl;
        
        // Run Flutter engine
        if (flutter_engine_run(engine) == NATIVE_API_SUCCESS) {
            std::cout << "Flutter engine running" << std::endl;
            
            // Simulate some interaction
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
            
            flutter_engine_shutdown(engine);
        }
        
        flutter_destroy_view(view);
    }
    
    flutter_engine_cleanup(engine);
}

void test_developer_sdk() {
    std::cout << "\n=== Testing Developer SDK ===" << std::endl;
    
    // Initialize SDK
    sdk_config_t config = {};
    strcpy(config.sdk_path, "/tmp/oaos-sdk-test");
    strcpy(config.tools_path, "/tmp/oaos-sdk-test/tools");
    config.enable_debugging = true;
    
    sdk_context_t* context = nullptr;
    if (sdk_init(&config, &context) != NATIVE_API_SUCCESS) {
        std::cerr << "Failed to initialize SDK" << std::endl;
        return;
    }
    
    // Get available templates
    sdk_project_template_t templates[10];
    size_t template_count = 10;
    if (sdk_get_available_templates(context, templates, &template_count) == NATIVE_API_SUCCESS) {
        std::cout << "Available project templates:" << std::endl;
        for (size_t i = 0; i < template_count; ++i) {
            std::cout << "  - " << templates[i].name << ": " << templates[i].description << std::endl;
        }
    }
    
    // Create a test project
    sdk_project_t* project = nullptr;
    if (sdk_create_project(context, "test_project", "/tmp/test_project", 
                          SDK_PROJECT_NATIVE_CPP, "native-cpp-basic", &project) == NATIVE_API_SUCCESS) {
        std::cout << "Created test project" << std::endl;
        
        // Add a dependency
        if (sdk_add_dependency(project, "oaos-ui-framework", "1.0.0") == NATIVE_API_SUCCESS) {
            std::cout << "Added UI framework dependency" << std::endl;
        }
        
        // Build the project
        sdk_build_config_t build_config = {};
        build_config.debug_build = true;
        strcpy(build_config.target_arch, "x86_64");
        
        if (sdk_build_project(project, &build_config) == NATIVE_API_SUCCESS) {
            std::cout << "Built project successfully" << std::endl;
        }
        
        sdk_close_project(project);
    }
    
    sdk_cleanup(context);
}

void service_event_handler(native_service_type_t service, const char* event, void* data, void* user_data) {
    std::cout << "Service event: " << service << " - " << event << std::endl;
    (void)data; (void)user_data;
}

int main() {
    std::cout << "OAOS Native API Demo" << std::endl;
    
    // Initialize Native API
    if (native_api_init() != NATIVE_API_SUCCESS) {
        std::cerr << "Failed to initialize Native API" << std::endl;
        return 1;
    }
    
    try {
        // Test various components
        test_system_services();
        test_webview();
        test_flutter_integration();
        test_developer_sdk();
        
        std::cout << "\n=== All tests completed ===" << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Demo failed with exception: " << e.what() << std::endl;
        native_api_cleanup();
        return 1;
    }
    
    // Cleanup
    native_api_cleanup();
    
    return 0;
}