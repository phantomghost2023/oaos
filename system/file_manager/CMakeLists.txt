# OAOS File Manager Application
cmake_minimum_required(VERSION 3.16)
project(oaos_file_manager)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)

# Include directories
include_directories(include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)

# File manager application sources
set(FILE_MANAGER_SOURCES
    src/core/file_manager_core.cpp
    src/core/file_system_manager.cpp
    src/core/encryption_manager.cpp
    src/ui/file_browser_screen.cpp
    src/ui/file_details_screen.cpp
    src/ui/media_preview_screen.cpp
    src/ui/file_operations_dialog.cpp
    src/ui/cloud_storage_screen.cpp
    src/ui/sharing_dialog.cpp
    src/storage/local_storage_provider.cpp
    src/storage/cloud_storage_provider.cpp
    src/storage/encrypted_storage_provider.cpp
    src/sharing/file_sharing_manager.cpp
    src/sharing/permission_manager.cpp
    src/media/media_preview_manager.cpp
    src/media/thumbnail_generator.cpp
    src/media/basic_editor.cpp
    src/security/file_security_manager.cpp
    src/main.cpp
)

# Create file manager application
add_executable(oaos_file_manager ${FILE_MANAGER_SOURCES})

# Link with system libraries
target_link_libraries(oaos_file_manager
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
target_compile_options(oaos_file_manager PRIVATE
    -Wall -Wextra -O2
    -fPIC
)

# Install file manager application
install(TARGETS oaos_file_manager
    RUNTIME DESTINATION bin
)

# Install file manager resources
install(DIRECTORY resources/
    DESTINATION share/oaos-file-manager
    FILES_MATCHING 
    PATTERN "*.png"
    PATTERN "*.svg"
    PATTERN "*.xml"
    PATTERN "*.json"
)

# Install desktop file
install(FILES oaos-file-manager.desktop
    DESTINATION share/applications
)

# Build tests
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()