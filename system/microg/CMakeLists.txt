cmake_minimum_required(VERSION 3.16)
project(oaos_microg VERSION 1.0.0 LANGUAGES C)

# Set C standard
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Compiler flags
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Werror")
set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -g -O0 -DDEBUG")
set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -O2 -DNDEBUG")

# Find required packages
find_package(Threads REQUIRED)

# Include directories
include_directories(include)

# Source files
set(MICROG_SOURCES
    src/microg_core.c
    src/microg_client.c
)

# Create shared library
add_library(oaos_microg SHARED ${MICROG_SOURCES})
target_link_libraries(oaos_microg Threads::Threads)

# Create static library
add_library(oaos_microg_static STATIC ${MICROG_SOURCES})
target_link_libraries(oaos_microg_static Threads::Threads)
set_target_properties(oaos_microg_static PROPERTIES OUTPUT_NAME oaos_microg)

# Set library properties
set_target_properties(oaos_microg PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
    PUBLIC_HEADER "include/oaos/microg.h"
)

# Tools
add_executable(microg_test tools/microg_test.c)
target_link_libraries(microg_test oaos_microg)

add_executable(microg_status tools/microg_status.c)
target_link_libraries(microg_status oaos_microg)

# Tests
add_executable(test_microg tests/test_microg.c)
target_link_libraries(test_microg oaos_microg)

# Enable testing
enable_testing()
add_test(NAME microg_unit_tests COMMAND test_microg)

# Installation
install(TARGETS oaos_microg oaos_microg_static
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    PUBLIC_HEADER DESTINATION include/oaos
)

install(TARGETS microg_test microg_status
    RUNTIME DESTINATION bin
)

# Install systemd service file
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/systemd/oaos-microg.service.in
    ${CMAKE_CURRENT_BINARY_DIR}/oaos-microg.service
    @ONLY
)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/oaos-microg.service
    DESTINATION lib/systemd/system
)

# Install configuration files
install(FILES config/microg.conf
    DESTINATION etc/oaos
)

# Create runtime directory
install(DIRECTORY DESTINATION var/run/oaos)

# Package configuration
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/oaos-microg.pc.in
    ${CMAKE_CURRENT_BINARY_DIR}/oaos-microg.pc
    @ONLY
)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/oaos-microg.pc
    DESTINATION lib/pkgconfig
)

# Documentation
install(FILES README.md IMPLEMENTATION_SUMMARY.md
    DESTINATION share/doc/oaos-microg
)