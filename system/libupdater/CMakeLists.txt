# Open Android OS Update Manager Library

cmake_minimum_required(VERSION 3.16)
project(oaos_update)

# Set C standard
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Compiler flags
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Werror")
set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -g -O0 -DDEBUG")
set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -O2 -DNDEBUG")

# Include directories
include_directories(include)

# Find required packages
find_package(PkgConfig REQUIRED)

# Check for compression libraries
find_package(ZLIB REQUIRED)
pkg_check_modules(LZMA liblzma)
pkg_check_modules(BZIP2 bzip2)

# Check for cryptographic libraries
find_package(OpenSSL REQUIRED)

# Update library source files
set(UPDATE_SOURCES
    src/update_client.c
)

# Update library headers
set(UPDATE_HEADERS
    include/oaos/update.h
)

# Create update library
add_library(oaos_update SHARED ${UPDATE_SOURCES})
add_library(oaos_update_static STATIC ${UPDATE_SOURCES})

# Link libraries
target_link_libraries(oaos_update 
    ${ZLIB_LIBRARIES}
    OpenSSL::SSL 
    OpenSSL::Crypto
    pthread
)

target_link_libraries(oaos_update_static 
    ${ZLIB_LIBRARIES}
    OpenSSL::SSL 
    OpenSSL::Crypto
    pthread
)

# Link optional compression libraries
if(LZMA_FOUND)
    target_link_libraries(oaos_update ${LZMA_LIBRARIES})
    target_link_libraries(oaos_update_static ${LZMA_LIBRARIES})
    target_include_directories(oaos_update PRIVATE ${LZMA_INCLUDE_DIRS})
    target_include_directories(oaos_update_static PRIVATE ${LZMA_INCLUDE_DIRS})
    add_definitions(-DHAVE_LZMA)
endif()

if(BZIP2_FOUND)
    target_link_libraries(oaos_update ${BZIP2_LIBRARIES})
    target_link_libraries(oaos_update_static ${BZIP2_LIBRARIES})
    target_include_directories(oaos_update PRIVATE ${BZIP2_INCLUDE_DIRS})
    target_include_directories(oaos_update_static PRIVATE ${BZIP2_INCLUDE_DIRS})
    add_definitions(-DHAVE_BZIP2)
endif()

# Set library properties
set_target_properties(oaos_update PROPERTIES
    VERSION 1.0.0
    SOVERSION 1
    PUBLIC_HEADER "${UPDATE_HEADERS}"
)

set_target_properties(oaos_update_static PROPERTIES
    OUTPUT_NAME oaos_update
    PUBLIC_HEADER "${UPDATE_HEADERS}"
)

# Update Manager service executable
add_executable(update_manager ../services/update_manager.c)
target_link_libraries(update_manager 
    oaos_update_static
    oaos_init_static
    pthread
)

# Update tests
add_executable(test_update tests/test_update.c)
target_link_libraries(test_update oaos_update_static)

# Enable testing
enable_testing()
add_test(NAME UpdateTests COMMAND test_update)

# Update tools
add_executable(update_check tools/update_check.c)
target_link_libraries(update_check oaos_update)

add_executable(update_install tools/update_install.c)
target_link_libraries(update_install oaos_update)

add_executable(update_rollback tools/update_rollback.c)
target_link_libraries(update_rollback oaos_update)

add_executable(snapshot_manager tools/snapshot_manager.c)
target_link_libraries(snapshot_manager oaos_update)

# Install targets
install(TARGETS oaos_update oaos_update_static update_manager
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    PUBLIC_HEADER DESTINATION include/oaos
)

# Install service files
install(FILES ../services/update_manager.service
    DESTINATION lib/systemd/system
    OPTIONAL
)

# Install configuration files
install(DIRECTORY config/
    DESTINATION etc/oaos/update
    FILES_MATCHING PATTERN "*.conf"
)

# Install update scripts
install(DIRECTORY scripts/
    DESTINATION usr/share/oaos/update
    FILES_MATCHING PATTERN "*.sh"
    PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
)

# Create update cache and snapshot directories
install(DIRECTORY DESTINATION var/cache/oaos/updates)
install(DIRECTORY DESTINATION var/lib/oaos/snapshots)

# Package configuration
set(CPACK_PACKAGE_NAME "oaos-update")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_PACKAGE_DESCRIPTION "Open Android OS Update Manager")
set(CPACK_PACKAGE_CONTACT "dev@oaos.org")

include(CPack)