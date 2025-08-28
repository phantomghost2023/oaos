cmake_minimum_required(VERSION 3.16)
project(oaos_package_manager VERSION 1.0.0 LANGUAGES C)

# Set C standard
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Compiler flags
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Werror")
set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -g -O0 -DDEBUG")
set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -O2 -DNDEBUG")

# Find required packages
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)

# Find dependencies
pkg_check_modules(LIBZIP REQUIRED libzip)
pkg_check_modules(OPENSSL REQUIRED openssl)
pkg_check_modules(CURL REQUIRED libcurl)
pkg_check_modules(JSON_C REQUIRED json-c)

# Include directories
include_directories(include)
include_directories(${LIBZIP_INCLUDE_DIRS})
include_directories(${OPENSSL_INCLUDE_DIRS})
include_directories(${CURL_INCLUDE_DIRS})
include_directories(${JSON_C_INCLUDE_DIRS})

# Source files
set(PACKAGE_MANAGER_SOURCES
    src/package_manager_core.c
    src/app_store_manager.c
)

# Create shared library
add_library(oaos_package_manager SHARED ${PACKAGE_MANAGER_SOURCES})
target_link_libraries(oaos_package_manager 
    Threads::Threads
    ${LIBZIP_LIBRARIES}
    ${OPENSSL_LIBRARIES}
    ${CURL_LIBRARIES}
    ${JSON_C_LIBRARIES}
)

# Create static library
add_library(oaos_package_manager_static STATIC ${PACKAGE_MANAGER_SOURCES})
target_link_libraries(oaos_package_manager_static 
    Threads::Threads
    ${LIBZIP_LIBRARIES}
    ${OPENSSL_LIBRARIES}
    ${CURL_LIBRARIES}
    ${JSON_C_LIBRARIES}
)
set_target_properties(oaos_package_manager_static PROPERTIES OUTPUT_NAME oaos_package_manager)

# Set library properties
set_target_properties(oaos_package_manager PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
    PUBLIC_HEADER "include/oaos/package_manager.h"
)

# Tools
add_executable(package_installer tools/package_installer.c)
target_link_libraries(package_installer oaos_package_manager)

add_executable(store_manager tools/store_manager.c)
target_link_libraries(store_manager oaos_package_manager)

# Tests
add_executable(test_package_manager tests/test_package_manager.c)
target_link_libraries(test_package_manager oaos_package_manager)

# Enable testing
enable_testing()
add_test(NAME package_manager_unit_tests COMMAND test_package_manager)

# Installation
install(TARGETS oaos_package_manager oaos_package_manager_static
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    PUBLIC_HEADER DESTINATION include/oaos
)

install(TARGETS package_installer store_manager
    RUNTIME DESTINATION bin
)

# Install systemd service file
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/systemd/oaos-package-manager.service.in
    ${CMAKE_CURRENT_BINARY_DIR}/oaos-package-manager.service
    @ONLY
)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/oaos-package-manager.service
    DESTINATION lib/systemd/system
)

# Install configuration files
install(FILES config/package_manager.conf
    DESTINATION etc/oaos
)

# Create runtime and cache directories
install(DIRECTORY DESTINATION var/lib/oaos)
install(DIRECTORY DESTINATION var/cache/oaos/stores)

# Package configuration
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/oaos-package-manager.pc.in
    ${CMAKE_CURRENT_BINARY_DIR}/oaos-package-manager.pc
    @ONLY
)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/oaos-package-manager.pc
    DESTINATION lib/pkgconfig
)

# Documentation
install(FILES README.md IMPLEMENTATION_SUMMARY.md
    DESTINATION share/doc/oaos-package-manager
)