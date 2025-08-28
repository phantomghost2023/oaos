# OAOS Android Migration Tools
cmake_minimum_required(VERSION 3.16)
project(oaos_migration_tools)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)

# Include directories
include_directories(include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)

# Migration tools sources
set(MIGRATION_SOURCES
    src/core/migration_manager.cpp
    src/core/android_backup_parser.cpp
    src/core/setup_wizard.cpp
    src/contacts/contact_importer.cpp
    src/contacts/vcard_parser.cpp
    src/messages/message_importer.cpp
    src/messages/sms_parser.cpp
    src/media/media_transfer_manager.cpp
    src/media/photo_importer.cpp
    src/media/video_importer.cpp
    src/media/audio_importer.cpp
    src/apps/app_data_migrator.cpp
    src/apps/package_analyzer.cpp
    src/security/migration_security.cpp
    src/ui/migration_wizard_ui.cpp
    src/ui/progress_dialog.cpp
    src/main.cpp
)

# Create migration tools application
add_executable(oaos_migration_tools ${MIGRATION_SOURCES})

# Link with system libraries
target_link_libraries(oaos_migration_tools
    oaos_ui_framework
    oaos_native_api
    oaos_hal
    oaos_privacy
    oaos_security
    oaos_file_manager
    pthread
    dl
    m
    crypto
    ssl
    sqlite3
)

# Compiler flags
target_compile_options(oaos_migration_tools PRIVATE
    -Wall -Wextra -O2
    -fPIC
)

# Install migration tools
install(TARGETS oaos_migration_tools
    RUNTIME DESTINATION bin
)

# Install migration resources
install(DIRECTORY resources/
    DESTINATION share/oaos-migration
    FILES_MATCHING 
    PATTERN "*.png"
    PATTERN "*.svg"
    PATTERN "*.xml"
    PATTERN "*.json"
)

# Install desktop file
install(FILES oaos-migration.desktop
    DESTINATION share/applications
)

# Build tests
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()