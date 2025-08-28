cmake_minimum_required(VERSION 3.16)
project(oaos_sdk)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../system/include)

# SDK Core sources
set(SDK_CORE_SOURCES
    src/core/sdk_manager.cpp
    src/core/project_manager.cpp
    src/core/build_system.cpp
    src/core/template_manager.cpp
)

# Development tools sources
set(DEV_TOOLS_SOURCES
    src/tools/debugger.cpp
    src/tools/profiler.cpp
    src/tools/log_analyzer.cpp
    src/tools/performance_monitor.cpp
    src/tools/memory_analyzer.cpp
)

# Code signing and publishing sources
set(SIGNING_SOURCES
    src/signing/code_signer.cpp
    src/signing/certificate_manager.cpp
    src/signing/app_publisher.cpp
    src/signing/store_uploader.cpp
)

# Emulator sources
set(EMULATOR_SOURCES
    src/emulator/device_emulator.cpp
    src/emulator/system_emulator.cpp
    src/emulator/hardware_simulation.cpp
    src/emulator/network_simulation.cpp
)

# Documentation generator sources
set(DOCS_SOURCES
    src/docs/doc_generator.cpp
    src/docs/api_extractor.cpp
    src/docs/markdown_generator.cpp
    src/docs/html_generator.cpp
)

# Create SDK library
add_library(oaos_sdk SHARED 
    ${SDK_CORE_SOURCES}
    ${DEV_TOOLS_SOURCES}
    ${SIGNING_SOURCES}
    ${EMULATOR_SOURCES}
    ${DOCS_SOURCES}
)

# Link libraries
target_link_libraries(oaos_sdk
    Threads::Threads
    jsoncpp
    OpenSSL::SSL
    OpenSSL::Crypto
)

# SDK command-line tools
add_executable(oaos-create-project tools/oaos-create-project.cpp)
target_link_libraries(oaos-create-project oaos_sdk)

add_executable(oaos-build tools/oaos-build.cpp)
target_link_libraries(oaos-build oaos_sdk)

add_executable(oaos-debug tools/oaos-debug.cpp)
target_link_libraries(oaos-debug oaos_sdk)

add_executable(oaos-profile tools/oaos-profile.cpp)
target_link_libraries(oaos-profile oaos_sdk)

add_executable(oaos-sign tools/oaos-sign.cpp)
target_link_libraries(oaos-sign oaos_sdk)

add_executable(oaos-publish tools/oaos-publish.cpp)
target_link_libraries(oaos-publish oaos_sdk)

add_executable(oaos-emulator tools/oaos-emulator.cpp)
target_link_libraries(oaos-emulator oaos_sdk)

add_executable(oaos-docs tools/oaos-docs.cpp)
target_link_libraries(oaos-docs oaos_sdk)

# Install SDK
install(TARGETS oaos_sdk
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

install(DIRECTORY include/
    DESTINATION include
    FILES_MATCHING PATTERN "*.h"
)

# Install tools
install(TARGETS 
    oaos-create-project
    oaos-build
    oaos-debug
    oaos-profile
    oaos-sign
    oaos-publish
    oaos-emulator
    oaos-docs
    RUNTIME DESTINATION bin
)

# Install SDK templates and resources
install(DIRECTORY templates/
    DESTINATION share/oaos-sdk/templates
)

install(DIRECTORY docs/
    DESTINATION share/oaos-sdk/docs
)

# Tests
enable_testing()
add_executable(test_sdk tests/test_sdk.cpp)
target_link_libraries(test_sdk oaos_sdk gtest gtest_main)
add_test(NAME sdk_tests COMMAND test_sdk)