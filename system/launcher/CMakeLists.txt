# OAOS System Launcher
cmake_minimum_required(VERSION 3.16)
project(oaos_launcher)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)

# Include directories
include_directories(include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)

# Launcher sources
set(LAUNCHER_SOURCES
    src/core/launcher_core.cpp
    src/core/application_manager.cpp
    src/ui/home_screen.cpp
    src/ui/app_drawer.cpp
    src/ui/widget_manager.cpp
    src/ui/settings_panel.cpp
    src/ui/notification_panel.cpp
    src/widgets/clock_widget.cpp
    src/widgets/weather_widget.cpp
    src/widgets/battery_widget.cpp
    src/widgets/network_widget.cpp
    src/widgets/calendar_widget.cpp
    src/gestures/gesture_handler.cpp
    src/search/app_search.cpp
    src/wallpaper/wallpaper_manager.cpp
    src/accessibility/launcher_accessibility.cpp
    src/main.cpp
)

# Create launcher executable
add_executable(oaos_launcher ${LAUNCHER_SOURCES})

# Link with system libraries
target_link_libraries(oaos_launcher
    oaos_ui_framework
    oaos_native_api
    oaos_hal
    oaos_privacy
    oaos_package_manager
    pthread
    dl
    m
)

# Compiler flags
target_compile_options(oaos_launcher PRIVATE
    -Wall -Wextra -O2
    -fPIC
)

# Install launcher
install(TARGETS oaos_launcher
    RUNTIME DESTINATION bin
)

# Install launcher resources
install(DIRECTORY resources/
    DESTINATION share/oaos-launcher
    FILES_MATCHING 
    PATTERN "*.png"
    PATTERN "*.svg"
    PATTERN "*.xml"
    PATTERN "*.json"
)

# Install desktop file
install(FILES oaos-launcher.desktop
    DESTINATION share/applications
)

# Build tests
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()