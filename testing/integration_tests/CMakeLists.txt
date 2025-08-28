cmake_minimum_required(VERSION 3.16)

# Integration test sources
set(INTEGRATION_TEST_SOURCES
    test_system_services_integration.cpp
    test_android_compatibility.cpp
    test_application_lifecycle.cpp
    test_data_migration.cpp
    test_security_integration.cpp
    test_ui_framework_integration.cpp
    test_backup_restore_integration.cpp
)

# Create integration test executable
add_executable(oaos_integration_tests ${INTEGRATION_TEST_SOURCES})

# Link with test framework and system libraries
target_link_libraries(oaos_integration_tests
    oaos_test_framework
    gtest
    gtest_main
    gmock
    gmock_main
)

# Add system library dependencies
target_link_libraries(oaos_integration_tests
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
target_include_directories(oaos_integration_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../system/include
)

# Add to test suite
add_test(NAME integration_tests COMMAND oaos_integration_tests)