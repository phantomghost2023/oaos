# Open Android OS Security Manager Library

cmake_minimum_required(VERSION 3.16)
project(oaos_security)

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
find_package(OpenSSL REQUIRED)

# Check for SELinux
pkg_check_modules(SELINUX libselinux)
if(SELINUX_FOUND)
    add_definitions(-DHAVE_SELINUX)
endif()

# Security library source files
set(SECURITY_SOURCES
    src/security_client.c
)

# Security library headers
set(SECURITY_HEADERS
    include/oaos/security.h
)

# Create security library
add_library(oaos_security SHARED ${SECURITY_SOURCES})
add_library(oaos_security_static STATIC ${SECURITY_SOURCES})

# Link libraries
target_link_libraries(oaos_security 
    OpenSSL::SSL 
    OpenSSL::Crypto
    pthread
)

target_link_libraries(oaos_security_static 
    OpenSSL::SSL 
    OpenSSL::Crypto
    pthread
)

# Link SELinux if available
if(SELINUX_FOUND)
    target_link_libraries(oaos_security ${SELINUX_LIBRARIES})
    target_link_libraries(oaos_security_static ${SELINUX_LIBRARIES})
    target_include_directories(oaos_security PRIVATE ${SELINUX_INCLUDE_DIRS})
    target_include_directories(oaos_security_static PRIVATE ${SELINUX_INCLUDE_DIRS})
endif()

# Set library properties
set_target_properties(oaos_security PROPERTIES
    VERSION 1.0.0
    SOVERSION 1
    PUBLIC_HEADER "${SECURITY_HEADERS}"
)

set_target_properties(oaos_security_static PROPERTIES
    OUTPUT_NAME oaos_security
    PUBLIC_HEADER "${SECURITY_HEADERS}"
)

# Security Manager service executable
add_executable(security_manager ../services/security_manager.c)
target_link_libraries(security_manager 
    oaos_security_static
    oaos_init_static
    pthread
)

# Security tests
add_executable(test_security tests/test_security.c)
target_link_libraries(test_security oaos_security_static)

# Enable testing
enable_testing()
add_test(NAME SecurityTests COMMAND test_security)

# Security tools
add_executable(security_scan tools/security_scan.c)
target_link_libraries(security_scan oaos_security)

add_executable(security_status tools/security_status.c)
target_link_libraries(security_status oaos_security)

# Install targets
install(TARGETS oaos_security oaos_security_static security_manager
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    PUBLIC_HEADER DESTINATION include/oaos
)

# Install service files
install(FILES ../services/security_manager.service
    DESTINATION lib/systemd/system
    OPTIONAL
)

# Install configuration files
install(DIRECTORY config/
    DESTINATION etc/oaos/security
    FILES_MATCHING PATTERN "*.conf"
)

# Install SELinux policies
if(SELINUX_FOUND)
    install(DIRECTORY selinux/
        DESTINATION etc/selinux/oaos
        FILES_MATCHING PATTERN "*.te" PATTERN "*.fc" PATTERN "*.if"
    )
endif()

# Create malware signature database directory
install(DIRECTORY DESTINATION var/lib/oaos/security)

# Package configuration
set(CPACK_PACKAGE_NAME "oaos-security")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_PACKAGE_DESCRIPTION "Open Android OS Security Manager")
set(CPACK_PACKAGE_CONTACT "dev@oaos.org")

include(CPack)