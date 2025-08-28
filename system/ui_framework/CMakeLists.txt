# OAOS UI Framework
cmake_minimum_required(VERSION 3.16)
project(oaos_ui_framework)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)
pkg_check_modules(VULKAN REQUIRED vulkan)
pkg_check_modules(EGL REQUIRED egl)
pkg_check_modules(GLES2 REQUIRED glesv2)

# Include directories
include_directories(include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)

# Source files
set(UI_FRAMEWORK_SOURCES
    src/graphics/graphics_context.cpp
    src/graphics/vulkan_renderer.cpp
    src/graphics/opengl_renderer.cpp
    src/ui/widget_base.cpp
    src/ui/material_components.cpp
    src/ui/layout_manager.cpp
    src/accessibility/accessibility_manager.cpp
    src/accessibility/screen_reader.cpp
    src/theming/theme_manager.cpp
    src/theming/color_scheme.cpp
    src/core/ui_framework_core.cpp
)

# Create UI framework library
add_library(oaos_ui_framework SHARED ${UI_FRAMEWORK_SOURCES})

# Link libraries
target_link_libraries(oaos_ui_framework
    ${VULKAN_LIBRARIES}
    ${EGL_LIBRARIES}
    ${GLES2_LIBRARIES}
    pthread
    m
)

# Compiler flags
target_compile_options(oaos_ui_framework PRIVATE
    ${VULKAN_CFLAGS_OTHER}
    ${EGL_CFLAGS_OTHER}
    ${GLES2_CFLAGS_OTHER}
    -Wall -Wextra -O2
)

# Install targets
install(TARGETS oaos_ui_framework
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

install(DIRECTORY include/oaos
    DESTINATION include
    FILES_MATCHING PATTERN "*.h"
)

# Build tools
add_subdirectory(tools)

# Build tests
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()