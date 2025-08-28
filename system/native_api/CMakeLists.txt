# OAOS Native API Layer
cmake_minimum_required(VERSION 3.16)
project(oaos_native_api)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)

# Check for optional dependencies
find_package(Rust QUIET)
find_package(Flutter QUIET)

# Include directories
include_directories(include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)

# Core Native API sources
set(NATIVE_API_SOURCES
    src/core/native_api_core.cpp
    src/core/system_service_bridge.cpp
    src/system/hal_api.cpp
    src/system/privacy_api.cpp
    src/system/security_api.cpp
    src/system/update_api.cpp
    src/system/package_api.cpp
    src/webview/webview_engine.cpp
    src/webview/chromium_backend.cpp
    src/integration/flutter_bridge.cpp
    src/integration/react_native_bridge.cpp
    src/sdk/developer_sdk.cpp
    src/debug/profiler.cpp
    src/debug/debugger.cpp
)

# Create Native API library
add_library(oaos_native_api SHARED ${NATIVE_API_SOURCES})

# Link with system libraries
target_link_libraries(oaos_native_api
    oaos_hal
    oaos_privacy
    oaos_security
    oaos_updater
    oaos_package_manager
    oaos_ui_framework
    pthread
    dl
    m
)

# Compiler flags
target_compile_options(oaos_native_api PRIVATE
    -Wall -Wextra -O2
    -fPIC
)

# Install targets
install(TARGETS oaos_native_api
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

install(DIRECTORY include/oaos
    DESTINATION include
    FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp"
)

# Build Rust components if available
if(Rust_FOUND)
    add_subdirectory(rust)
endif()

# Build Flutter integration if available
if(Flutter_FOUND)
    add_subdirectory(flutter)
endif()

# Build tools and SDK
add_subdirectory(tools)
add_subdirectory(sdk)

# Build tests
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()