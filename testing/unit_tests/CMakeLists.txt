cmake_minimum_required(VERSION 3.16)

# Unit test sources
set(UNIT_TEST_SOURCES
    test_hal.cpp
    test_init.cpp
    test_privacy_manager.cpp
    test_security_manager.cpp
    test_update_manager.cpp
    test_package_manager.cpp
    test_ui_framework.cpp
    test_native_api.cpp
    test_launcher.cpp
    test_settings.cpp
    test_file_manager.cpp
    test_migration_tools.cpp
    test_backup_system.cpp
)

# Create unit test executable
add_executable(oaos_unit_tests ${UNIT_TEST_SOURCES})

# Link with test framework and system libraries
target_link_libraries(oaos_unit_tests
    oaos_test_framework
    gtest
    gtest_main
    gmock
    gmock_main
)

# Add system library dependencies
target_link_libraries(oaos_unit_tests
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
target_include_directories(oaos_unit_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../system/include
)

# Add to test suite
add_test(NAME unit_tests COMMAND oaos_unit_tests)