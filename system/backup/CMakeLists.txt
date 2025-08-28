cmake_minimum_required(VERSION 3.16)
project(oaos_backup)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)
find_package(OpenSSL REQUIRED)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)

# Source files
set(BACKUP_SOURCES
    src/core/backup_manager.cpp
    src/core/backup_engine.cpp
    src/encryption/backup_encryption.cpp
    src/incremental/incremental_backup.cpp
    src/deduplication/dedup_engine.cpp
    src/cloud/cloud_backup_client.cpp
    src/verification/integrity_checker.cpp
    src/restore/restore_engine.cpp
)

# Create backup library
add_library(oaos_backup SHARED ${BACKUP_SOURCES})

# Link libraries
target_link_libraries(oaos_backup
    OpenSSL::SSL
    OpenSSL::Crypto
    pthread
    jsoncpp
)

# Install targets
install(TARGETS oaos_backup
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

install(DIRECTORY include/
    DESTINATION include
    FILES_MATCHING PATTERN "*.h"
)

# Build tools
add_executable(backup_tool tools/backup_tool.cpp)
target_link_libraries(backup_tool oaos_backup)

add_executable(restore_tool tools/restore_tool.cpp)
target_link_libraries(restore_tool oaos_backup)

# Tests
enable_testing()
add_executable(test_backup tests/test_backup.cpp)
target_link_libraries(test_backup oaos_backup)
add_test(NAME backup_tests COMMAND test_backup)