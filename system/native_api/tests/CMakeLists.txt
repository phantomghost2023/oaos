# Native API Tests
cmake_minimum_required(VERSION 3.16)

# Find test framework
enable_testing()

# Test sources
set(TEST_SOURCES
    test_native_api.cpp
    test_system_services.cpp
    test_webview.cpp
    test_flutter_integration.cpp
    test_react_native_integration.cpp
    test_developer_sdk.cpp
    test_debug_tools.cpp
)

# Create test executable
add_executable(native_api_tests ${TEST_SOURCES})
target_link_libraries(native_api_tests oaos_native_api)

# Add tests
add_test(NAME native_api_tests COMMAND native_api_tests)

# Individual test executables for easier debugging
add_executable(test_system_services_only test_system_services.cpp)
target_link_libraries(test_system_services_only oaos_native_api)

add_executable(test_webview_only test_webview.cpp)
target_link_libraries(test_webview_only oaos_native_api)

add_executable(test_sdk_only test_developer_sdk.cpp)
target_link_libraries(test_sdk_only oaos_native_api)