cmake_minimum_required(VERSION 3.16)
project(oaos_performance)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)

# Performance optimization sources
set(PERFORMANCE_SOURCES
    src/core/performance_manager.cpp
    src/memory/memory_optimizer.cpp
    src/memory/memory_monitor.cpp
    src/memory/garbage_collector.cpp
    src/battery/battery_optimizer.cpp
    src/battery/power_manager.cpp
    src/battery/thermal_manager.cpp
    src/process/process_scheduler.cpp
    src/process/background_manager.cpp
    src/process/priority_manager.cpp
    src/monitoring/resource_monitor.cpp
    src/monitoring/performance_metrics.cpp
    src/monitoring/alert_manager.cpp
    src/optimization/cpu_optimizer.cpp
    src/optimization/io_optimizer.cpp
    src/optimization/network_optimizer.cpp
)

# Create performance library
add_library(oaos_performance SHARED ${PERFORMANCE_SOURCES})

# Link libraries
target_link_libraries(oaos_performance
    Threads::Threads
    jsoncpp
    oaos_hal
    oaos_privacy
)

# Performance monitoring daemon
add_executable(oaos-performance-daemon
    src/daemon/performance_daemon.cpp
)

target_link_libraries(oaos-performance-daemon
    oaos_performance
    Threads::Threads
)

# Performance optimization tools
add_executable(oaos-memory-optimizer tools/memory_optimizer.cpp)
target_link_libraries(oaos-memory-optimizer oaos_performance)

add_executable(oaos-battery-optimizer tools/battery_optimizer.cpp)
target_link_libraries(oaos-battery-optimizer oaos_performance)

add_executable(oaos-process-manager tools/process_manager.cpp)
target_link_libraries(oaos-process-manager oaos_performance)

add_executable(oaos-resource-monitor tools/resource_monitor.cpp)
target_link_libraries(oaos-resource-monitor oaos_performance)

# Install targets
install(TARGETS oaos_performance
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

install(DIRECTORY include/
    DESTINATION include
    FILES_MATCHING PATTERN "*.h"
)

install(TARGETS 
    oaos-performance-daemon
    oaos-memory-optimizer
    oaos-battery-optimizer
    oaos-process-manager
    oaos-resource-monitor
    RUNTIME DESTINATION bin
)

# Tests
enable_testing()
add_executable(test_performance tests/test_performance.cpp)
target_link_libraries(test_performance oaos_performance gtest gtest_main)
add_test(NAME performance_tests COMMAND test_performance)