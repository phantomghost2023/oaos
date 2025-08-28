# Native API Tools
cmake_minimum_required(VERSION 3.16)

# Native API Demo
add_executable(native_api_demo native_api_demo.cpp)
target_link_libraries(native_api_demo oaos_native_api)

# WebView Test Tool
add_executable(webview_test webview_test.cpp)
target_link_libraries(webview_test oaos_native_api)

# Flutter Integration Test
add_executable(flutter_test flutter_test.cpp)
target_link_libraries(flutter_test oaos_native_api)

# React Native Integration Test
add_executable(react_native_test react_native_test.cpp)
target_link_libraries(react_native_test oaos_native_api)

# SDK Test Tool
add_executable(sdk_test sdk_test.cpp)
target_link_libraries(sdk_test oaos_native_api)

# Debug Tools Test
add_executable(debug_tools_test debug_tools_test.cpp)
target_link_libraries(debug_tools_test oaos_native_api)

# System Service Bridge Test
add_executable(service_bridge_test service_bridge_test.cpp)
target_link_libraries(service_bridge_test oaos_native_api)

# Install tools
install(TARGETS 
    native_api_demo
    webview_test
    flutter_test
    react_native_test
    sdk_test
    debug_tools_test
    service_bridge_test
    RUNTIME DESTINATION bin
)