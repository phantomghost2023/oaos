cmake_minimum_required(VERSION 3.16)

# Performance test sources
set(PERFORMANCE_TEST_SOURCES
    benchmark_system_services.cpp
    benchmark_file_operations.cpp
    benchmark_crypto_operations.cpp
    benchmark_network_operations.cpp
    benchmark_ui_rendering.cpp
    benchmark_backup_operations.cpp
)

# Create performance test executable
add_executable(oaos_performance_tests ${PERFORMANCE_TEST_SOURCES})

# Link with benchmark framework and system libraries
target_link_libraries(oaos_performance_tests
    benchmark::benchmark
    oaos_test_framework
    gtest
    gmock
)

# Add system library dependencies
target_link_libraries(oaos_performance_tests
    oaos_hal
    oaos_init
    oaos_privacy
    oaos_security
    oaos_updater
    oaos_package_manager
    oaos_ui_framework
    oaos_native_api
    oaos_launcher
    oaos_settings
    oaos_file_manager
    oaos_migration_tools
    oaos_backup
)

# Include directories
target_include_directories(oaos_performance_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../system/include
)

# Add to test suite
add_test(NAME performance_tests COMMAND oaos_performance_tests)