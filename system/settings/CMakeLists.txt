# OAOS Settings Application
cmake_minimum_required(VERSION 3.16)
project(oaos_settings)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)

# Include directories
include_directories(include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)

# Settings application sources
set(SETTINGS_SOURCES
    src/core/settings_core.cpp
    src/core/settings_manager.cpp
    src/ui/settings_main_screen.cpp
    src/ui/privacy_settings.cpp
    src/ui/security_settings.cpp
    src/ui/network_settings.cpp
    src/ui/display_settings.cpp
    src/ui/sound_settings.cpp
    src/ui/accessibility_settings.cpp
    src/ui/developer_options.cpp
    src/ui/backup_restore.cpp
    src/ui/about_system.cpp
    src/privacy/permission_manager.cpp
    src/privacy/data_usage_monitor.cpp
    src/network/wifi_manager.cpp
    src/network/mobile_data_manager.cpp
    src/network/vpn_manager.cpp
    src/backup/backup_manager.cpp
    src/backup/restore_manager.cpp
    src/developer/debug_options.cpp
    src/developer/performance_monitor.cpp
    src/main.cpp
)

# Create settings application
add_executable(oaos_settings ${SETTINGS_SOURCES})

# Link with system libraries
target_link_libraries(oaos_settings
    oaos_ui_framework
    oaos_native_api
    oaos_hal
    oaos_privacy
    oaos_security
    oaos_updater
    oaos_package_manager
    pthread
    dl
    m
)

# Compiler flags
target_compile_options(oaos_settings PRIVATE
    -Wall -Wextra -O2
    -fPIC
)

# Install settings application
install(TARGETS oaos_settings
    RUNTIME DESTINATION bin
)

# Install settings resources
install(DIRECTORY resources/
    DESTINATION share/oaos-settings
    FILES_MATCHING 
    PATTERN "*.png"
    PATTERN "*.svg"
    PATTERN "*.xml"
    PATTERN "*.json"
)

# Install desktop file
install(FILES oaos-settings.desktop
    DESTINATION share/applications
)

# Build tests
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()