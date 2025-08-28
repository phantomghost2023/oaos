cmake_minimum_required(VERSION 3.16)

# Security test sources
set(SECURITY_TEST_SOURCES
    test_penetration.cpp
    test_cryptography.cpp
    test_network_security.cpp
    test_system_security.cpp
    test_application_security.cpp
    test_backup_security.cpp
)

# Create security test executable
add_executable(oaos_security_tests ${SECURITY_TEST_SOURCES})

# Link with test framework and system libraries
target_link_libraries(oaos_security_tests
    oaos_test_framework
    gtest
    gtest_main
    gmock
    gmock_main
    OpenSSL::SSL
    OpenSSL::Crypto
    curl
)

# Add system library dependencies
target_link_libraries(oaos_security_tests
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
target_include_directories(oaos_security_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../system/include
)

# Add to test suite
add_test(NAME security_tests COMMAND oaos_security_tests)