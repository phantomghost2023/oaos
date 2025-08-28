# OAOS Native API Layer

The OAOS Native API Layer provides a comprehensive set of APIs for native application development on the Open Android OS platform. It serves as the bridge between applications and system services, offering support for multiple development frameworks and providing essential tools for developers.

## Features

### Core Native API
- **System Service Bridge**: Unified access to all OAOS system services
- **Asynchronous Operations**: Non-blocking API calls with callback support
- **Event System**: Real-time notifications from system services
- **Error Handling**: Comprehensive error reporting and recovery

### WebView Engine
- **Chromium-based**: Modern web engine with privacy enhancements
- **JavaScript Integration**: Secure JavaScript execution environment
- **Privacy Features**: Built-in ad blocking and tracking protection
- **Custom User Agent**: OAOS-specific user agent string
- **Content Filtering**: Configurable content blocking rules

### Flutter Integration
- **Native Flutter Engine**: Full Flutter runtime integration
- **Platform Channels**: Bidirectional communication with Flutter apps
- **OAOS System Channels**: Pre-configured channels for system services
- **Hot Reload Support**: Development-time hot reload capabilities
- **Custom Plugins**: Support for OAOS-specific Flutter plugins

### React Native Integration
- **JavaScript Runtime**: Hermes-based JavaScript engine
- **Native Modules**: Bridge for accessing OAOS system services
- **Metro Bundler**: Development server integration
- **Flipper Support**: Debugging and profiling tools
- **Custom Components**: OAOS-specific React Native components

### Developer SDK
- **Project Templates**: Ready-to-use project scaffolding
- **Build System**: Integrated build tools for multiple languages
- **Dependency Management**: Package management and resolution
- **Code Generation**: Automatic binding generation
- **Documentation**: Integrated API documentation

### Debugging and Profiling
- **Native Debugger**: GDB-based debugging support
- **Performance Profiler**: CPU, memory, and GPU profiling
- **Memory Leak Detection**: Automatic leak detection and reporting
- **Network Monitoring**: Request/response tracking
- **Battery Analysis**: Power consumption profiling

## Architecture

```
┌─────────────────────────────────────────┐
│              Applications               │
├─────────────────────────────────────────┤
│         Native API Layer (C/C++)       │
├─────────────────────────────────────────┤
│  ┌─────────────┐ ┌─────────────────────┐ │
│  │   WebView   │ │  Flutter/RN Bridge │ │
│  │   Engine    │ │                     │ │
│  └─────────────┘ └─────────────────────┘ │
├─────────────────────────────────────────┤
│         System Service Bridge           │
├─────────────────────────────────────────┤
│              OAOS Services              │
│   HAL │ Privacy │ Security │ Updates    │
└─────────────────────────────────────────┘
```

## Quick Start

### Basic Native API Usage

```c
#include "oaos/native_api.h"
#include "oaos/system_services.h"

int main() {
    // Initialize the Native API
    if (native_api_init() != NATIVE_API_SUCCESS) {
        return 1;
    }
    
    // Create API context
    native_api_context_t* context = native_api_create_context();
    
    // Connect to HAL service
    native_service_handle_t* hal_handle;
    native_api_connect_service(context, NATIVE_SERVICE_HAL, &hal_handle);
    
    // Get sensor list
    uint32_t sensor_ids[10];
    size_t sensor_count = 10;
    hal_get_sensor_list(hal_handle, sensor_ids, &sensor_count);
    
    // Cleanup
    native_api_disconnect_service(hal_handle);
    native_api_destroy_context(context);
    native_api_cleanup();
    
    return 0;
}
```

### WebView Integration

```c
#include "oaos/webview.h"

// Initialize WebView engine
webview_config_t config = {
    .javascript_enabled = true,
    .privacy_mode = true,
    .user_agent = "OAOS App/1.0"
};

webview_engine_t* engine;
webview_engine_init(&config, &engine);

// Create WebView instance
webview_instance_t* webview;
webview_create_instance(engine, 800, 600, &webview);

// Load content
webview_load_url(webview, "https://example.com");

// Execute JavaScript
webview_execute_javascript(webview, "console.log('Hello OAOS!');", NULL, NULL);
```

### Flutter Integration

```c
#include "oaos/flutter_integration.h"

// Initialize Flutter engine
flutter_config_t config = {
    .assets_path = "/data/flutter/assets",
    .enable_impeller = true,
    .window_width = 800,
    .window_height = 600
};

flutter_engine_t* engine;
flutter_engine_init(&config, &engine);

// Setup OAOS system channels
flutter_setup_oaos_channels(engine);

// Create Flutter view
flutter_view_t* view;
flutter_create_view(engine, 800, 600, &view);

// Run Flutter app
flutter_engine_run(engine);
```

### Developer SDK Usage

```c
#include "oaos/developer_sdk.h"

// Initialize SDK
sdk_config_t config = {
    .sdk_path = "/opt/oaos-sdk",
    .enable_debugging = true
};

sdk_context_t* sdk_context;
sdk_init(&config, &sdk_context);

// Create new project
sdk_project_t* project;
sdk_create_project(sdk_context, "MyApp", "/home/user/MyApp", 
                   SDK_PROJECT_FLUTTER, "flutter-basic", &project);

// Add dependencies
sdk_add_dependency(project, "oaos-ui-framework", "1.0.0");

// Build project
sdk_build_config_t build_config = {
    .debug_build = true,
    .target_arch = "arm64"
};
sdk_build_project(project, &build_config);
```

## System Service APIs

### HAL Service
```c
// Sensor management
hal_get_sensor_list(handle, sensor_ids, &count);
hal_enable_sensor(handle, sensor_id, true);
hal_read_sensor_data(handle, sensor_id, &data);

// Camera operations
hal_camera_start_preview(handle, camera_id);
hal_camera_capture_frame(handle, camera_id, &frame);

// Audio operations
hal_audio_start_recording(handle);
hal_audio_read_data(handle, &audio_data);
```

### Privacy Service
```c
// Permission management
privacy_check_permission(handle, "app_name", "camera", &granted);
privacy_request_permission(handle, "app_name", "location");
privacy_get_access_log(handle, "app_name", logs, &count);

// Data management
privacy_clear_data(handle, "app_name", "location_data");
```

### Security Service
```c
// App scanning
security_scan_app(handle, "/path/to/app.apk", &scan_result);
security_get_threats(handle, threats, &count);

// System protection
security_enable_protection(handle, "malware_detection", true);
security_get_system_status(handle, status_buffer, buffer_size);
```

## Building

### Prerequisites
- CMake 3.16 or later
- C++17 compatible compiler
- OAOS system libraries
- Optional: Flutter SDK, React Native CLI

### Build Commands
```bash
mkdir build
cd build
cmake ..
make -j$(nproc)
```

### Build Options
```bash
# Enable Flutter support
cmake -DWITH_FLUTTER=ON ..

# Enable React Native support
cmake -DWITH_REACT_NATIVE=ON ..

# Enable debugging tools
cmake -DWITH_DEBUG_TOOLS=ON ..

# Build tests
cmake -DBUILD_TESTING=ON ..
make test
```

## Testing

Run the comprehensive test suite:
```bash
cd build
make test
```

Or run individual test components:
```bash
./tests/test_native_api
./tests/test_webview_only
./tests/test_sdk_only
```

## Tools

### Native API Demo
```bash
./tools/native_api_demo
```
Demonstrates all major Native API features.

### WebView Test Tool
```bash
./tools/webview_test
```
Interactive WebView testing and debugging.

### Flutter Integration Test
```bash
./tools/flutter_test
```
Tests Flutter engine integration and platform channels.

### SDK Test Tool
```bash
./tools/sdk_test
```
Tests project creation, building, and dependency management.

## Development

### Adding New System Services

1. Define service interface in `include/oaos/system_services.h`
2. Implement service bridge in `src/core/system_service_bridge.cpp`
3. Add service-specific API functions
4. Update tests and documentation

### Creating Custom WebView Extensions

1. Extend `ChromiumBackend` class
2. Add custom JavaScript bindings
3. Implement privacy and security features
4. Test with WebView test tool

### Developing Flutter Plugins

1. Create plugin template with SDK
2. Implement native side in C++
3. Create Dart bindings
4. Register with Flutter engine

## API Reference

### Core Functions
- `native_api_init()` - Initialize the Native API system
- `native_api_create_context()` - Create API context
- `native_api_connect_service()` - Connect to system service
- `native_api_call_service()` - Make synchronous service call
- `native_api_call_service_async()` - Make asynchronous service call

### WebView Functions
- `webview_engine_init()` - Initialize WebView engine
- `webview_create_instance()` - Create WebView instance
- `webview_load_url()` - Load URL in WebView
- `webview_execute_javascript()` - Execute JavaScript code
- `webview_set_privacy_mode()` - Enable/disable privacy mode

### Flutter Functions
- `flutter_engine_init()` - Initialize Flutter engine
- `flutter_create_view()` - Create Flutter view
- `flutter_register_method_channel()` - Register platform channel
- `flutter_send_method_call()` - Send method call to Flutter
- `flutter_setup_oaos_channels()` - Setup system service channels

### SDK Functions
- `sdk_init()` - Initialize developer SDK
- `sdk_create_project()` - Create new project
- `sdk_build_project()` - Build project
- `sdk_add_dependency()` - Add project dependency
- `sdk_generate_bindings()` - Generate language bindings

## Error Handling

All Native API functions return `native_api_result_t` with these possible values:
- `NATIVE_API_SUCCESS` - Operation completed successfully
- `NATIVE_API_ERROR_INVALID_PARAM` - Invalid parameter provided
- `NATIVE_API_ERROR_NOT_INITIALIZED` - API not initialized
- `NATIVE_API_ERROR_SERVICE_UNAVAILABLE` - System service unavailable
- `NATIVE_API_ERROR_PERMISSION_DENIED` - Permission denied
- `NATIVE_API_ERROR_TIMEOUT` - Operation timed out
- `NATIVE_API_ERROR_OUT_OF_MEMORY` - Out of memory
- `NATIVE_API_ERROR_UNKNOWN` - Unknown error

Use `native_api_get_error_string()` to get human-readable error descriptions.

## Performance Considerations

### Memory Management
- Use RAII patterns for automatic cleanup
- Avoid memory leaks with proper handle management
- Monitor memory usage with profiling tools

### Threading
- Native API is thread-safe
- Use async calls for long-running operations
- Avoid blocking the main thread

### Optimization
- Cache service handles when possible
- Use batch operations for multiple calls
- Profile performance-critical code paths

## Security

### WebView Security
- Content Security Policy enforcement
- JavaScript sandboxing
- Automatic security updates
- Privacy-focused defaults

### Service Access Control
- Permission-based service access
- Secure IPC communication
- Audit logging for sensitive operations
- Runtime security monitoring

## Contributing

1. Follow the existing code style and conventions
2. Add comprehensive tests for new features
3. Update documentation for API changes
4. Ensure backward compatibility
5. Test with multiple development frameworks

## License

This project is licensed under the GPL v3 License - see the LICENSE file for details.

## Roadmap

### Version 1.1
- [ ] Rust API bindings
- [ ] Advanced debugging features
- [ ] Performance optimization tools
- [ ] Extended WebView capabilities

### Version 1.2
- [ ] Kotlin/Native support
- [ ] Advanced profiling tools
- [ ] Cloud debugging support
- [ ] Enhanced security features

### Version 2.0
- [ ] WebAssembly runtime
- [ ] Advanced AI/ML integration
- [ ] Cross-platform development
- [ ] Enhanced developer tools