cmake_minimum_required(VERSION 3.20)
project(OpenAndroidOS VERSION 0.1.0 LANGUAGES C CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build configuration
set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type")
set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "RelWithDebInfo")

# Platform detection
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(OAOS_TARGET_PLATFORM "linux")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Android")
    set(OAOS_TARGET_PLATFORM "android")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set(OAOS_TARGET_PLATFORM "linux")  # Cross-compile to Linux target
    message(STATUS "Windows host detected - will cross-compile to Linux target")
else()
    message(FATAL_ERROR "Unsupported platform: ${CMAKE_SYSTEM_NAME}")
endif()

# Cross-compilation support
if(DEFINED ENV{CROSS_COMPILE})
    set(CMAKE_C_COMPILER $ENV{CROSS_COMPILE}gcc)
    set(CMAKE_CXX_COMPILER $ENV{CROSS_COMPILE}g++)
endif()

# Compiler flags
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Werror")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Werror")

# Security hardening flags
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fstack-protector-strong -D_FORTIFY_SOURCE=2")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fstack-protector-strong -D_FORTIFY_SOURCE=2")

# Position Independent Code
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${CMAKE_SOURCE_DIR}/system/include)

# Add subdirectories
add_subdirectory(kernel)
add_subdirectory(system)
add_subdirectory(framework)
add_subdirectory(apps)
add_subdirectory(tools/sdk)
add_subdirectory(testing)

# Install configuration
set(CMAKE_INSTALL_PREFIX "/system" CACHE PATH "Install prefix")

# Package configuration
set(CPACK_PACKAGE_NAME "OpenAndroidOS")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Open source Android alternative")
set(CPACK_GENERATOR "TGZ")
include(CPack)