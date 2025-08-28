# OAOS File Manager Tests
cmake_minimum_required(VERSION 3.16)

# Find Google Test
find_package(GTest REQUIRED)
find_package(Threads REQUIRED)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../src)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../include)

# Test sources
set(TEST_SOURCES
    test_file_manager.cpp
)

# Create test executable
add_executable(test_oaos_file_manager ${TEST_SOURCES})

# Link with libraries
target_link_libraries(test_oaos_file_manager
    GTest::GTest
    GTest::Main
    Threads::Threads
    oaos_ui_framework
    oaos_native_api
    oaos_hal
    oaos_privacy
    oaos_security
    oaos_package_manager
    pthread
    dl
    m
    crypto
    ssl
)

# Compiler flags
target_compile_options(test_oaos_file_manager PRIVATE
    -Wall -Wextra -O2
    -fPIC
)

# Add test to CTest
add_test(NAME FileManagerTests COMMAND test_oaos_file_manager)