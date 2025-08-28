# Open Android OS Compatibility Layer

cmake_minimum_required(VERSION 3.16)
project(oaos_compatibility)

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

# Check for Android-related libraries
pkg_check_modules(ZLIB zlib)
pkg_check_modules(EXPAT expat)

# ART Integration library source files
set(ART_SOURCES
    src/art_client.c
)

# ART Integration library headers
set(ART_HEADERS
    include/oaos/art_integration.h
)

# Create ART integration library
add_library(oaos_art SHARED ${ART_SOURCES})
add_library(oaos_art_static STATIC ${ART_SOURCES})

# Link libraries
target_link_libraries(oaos_art 
    OpenSSL::SSL 
    OpenSSL::Crypto
    pthread
    dl
)

target_link_libraries(oaos_art_static 
    OpenSSL::SSL 
    OpenSSL::Crypto
    pthread
    dl
)

# Link optional libraries
if(ZLIB_FOUND)
    target_link_libraries(oaos_art ${ZLIB_LIBRARIES})
    target_link_libraries(oaos_art_static ${ZLIB_LIBRARIES})
    target_include_directories(oaos_art PRIVATE ${ZLIB_INCLUDE_DIRS})
    target_include_directories(oaos_art_static PRIVATE ${ZLIB_INCLUDE_DIRS})
    add_definitions(-DHAVE_ZLIB)
endif()

if(EXPAT_FOUND)
    target_link_libraries(oaos_art ${EXPAT_LIBRARIES})
    target_link_libraries(oaos_art_static ${EXPAT_LIBRARIES})
    target_include_directories(oaos_art PRIVATE ${EXPAT_INCLUDE_DIRS})
    target_include_directories(oaos_art_static PRIVATE ${EXPAT_INCLUDE_DIRS})
    add_definitions(-DHAVE_EXPAT)
endif()

# Set library properties
set_target_properties(oaos_art PROPERTIES
    VERSION 1.0.0
    SOVERSION 1
    PUBLIC_HEADER "${ART_HEADERS}"
)

set_target_properties(oaos_art_static PROPERTIES
    OUTPUT_NAME oaos_art
    PUBLIC_HEADER "${ART_HEADERS}"
)

# ART Integration service executable
add_executable(art_integration art_integration.c)
target_link_libraries(art_integration 
    oaos_art_static
    oaos_security_static
    oaos_privacy_static
    oaos_init_static
    pthread
    dl
)

# ART Integration tests
add_executable(test_art_integration tests/test_art_integration.c)
target_link_libraries(test_art_integration oaos_art_static)

# Enable testing
enable_testing()
add_test(NAME ARTIntegrationTests COMMAND test_art_integration)

# ART Integration tools
add_executable(apk_installer tools/apk_installer.c)
target_link_libraries(apk_installer oaos_art)

add_executable(android_launcher tools/android_launcher.c)
target_link_libraries(android_launcher oaos_art)

add_executable(art_manager tools/art_manager.c)
target_link_libraries(art_manager oaos_art)

# Install targets
install(TARGETS oaos_art oaos_art_static art_integration
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    PUBLIC_HEADER DESTINATION include/oaos
)

# Install service files
install(FILES art_integration.service
    DESTINATION lib/systemd/system
    OPTIONAL
)

# Install configuration files
install(DIRECTORY config/
    DESTINATION etc/oaos/compatibility
    FILES_MATCHING PATTERN "*.conf"
)

# Install ART runtime files (if available)
install(DIRECTORY art/
    DESTINATION usr/share/oaos/art
    FILES_MATCHING PATTERN "*.so" PATTERN "*.jar" PATTERN "*.xml"
    OPTIONAL
)

# Create Android app directories
install(DIRECTORY DESTINATION data/data)
install(DIRECTORY DESTINATION data/dalvik-cache)
install(DIRECTORY DESTINATION var/cache/oaos/apks)

# Package configuration
set(CPACK_PACKAGE_NAME "oaos-compatibility")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_PACKAGE_DESCRIPTION "Open Android OS Android Compatibility Layer")
set(CPACK_PACKAGE_CONTACT "dev@oaos.org")

include(CPack)