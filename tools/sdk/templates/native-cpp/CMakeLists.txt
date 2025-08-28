cmake_minimum_required(VERSION 3.16)
project({{PROJECT_NAME}} VERSION {{PROJECT_VERSION}})

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find OAOS SDK
find_package(PkgConfig REQUIRED)
find_path(OAOS_INCLUDE_DIR oaos/native_api.h
    PATHS /usr/include /usr/local/include ${CMAKE_INSTALL_PREFIX}/include
)

if(NOT OAOS_INCLUDE_DIR)
    message(FATAL_ERROR "OAOS SDK not found. Please install the OAOS development package.")
endif()

# Include directories
include_directories(${OAOS_INCLUDE_DIR})
include_directories(src)

# Source files
set(SOURCES
    src/main.cpp
    src/application.cpp
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Link OAOS libraries
target_link_libraries(${PROJECT_NAME}
    oaos_native_api
    oaos_ui_framework
)

# Install
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)

# Package information
set(CPACK_PACKAGE_NAME "{{PACKAGE_NAME}}")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION "{{PROJECT_DESCRIPTION}}")
set(CPACK_PACKAGE_CONTACT "{{PROJECT_AUTHOR}}")
include(CPack)