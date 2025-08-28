cmake_minimum_required(VERSION 3.16)
project(oaos_testing)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)

# Include Google Test
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/03597a01ee50f33f9142fd2d6828d5a41ede87a9.zip
)
FetchContent_MakeAvailable(googletest)

# Include Google Benchmark
FetchContent_Declare(
  googlebenchmark
  URL https://github.com/google/benchmark/archive/v1.8.3.zip
)
FetchContent_MakeAvailable(googlebenchmark)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../system/include)

# Test framework sources
set(TEST_FRAMEWORK_SOURCES
    src/framework/test_runner.cpp
    src/framework/test_fixture.cpp
    src/framework/mock_system.cpp
    src/framework/test_utils.cpp
)

# Create test framework library
add_library(oaos_test_framework STATIC ${TEST_FRAMEWORK_SOURCES})
target_link_libraries(oaos_test_framework
    gtest
    gtest_main
    gmock
    gmock_main
    Threads::Threads
)

# Unit tests
add_subdirectory(unit_tests)

# Integration tests
add_subdirectory(integration_tests)

# Performance tests
add_subdirectory(performance_tests)

# Security tests
add_subdirectory(security_tests)

# System tests
add_subdirectory(system_tests)

# Test runner executable
add_executable(oaos_test_runner
    src/main/test_runner_main.cpp
)

target_link_libraries(oaos_test_runner
    oaos_test_framework
    gtest
    gtest_main
)

# Performance benchmark runner
add_executable(oaos_benchmark_runner
    src/main/benchmark_runner_main.cpp
)

target_link_libraries(oaos_benchmark_runner
    benchmark::benchmark
    oaos_test_framework
)

# Security test runner
add_executable(oaos_security_test_runner
    src/main/security_test_runner_main.cpp
)

target_link_libraries(oaos_security_test_runner
    oaos_test_framework
)

# Enable testing
enable_testing()

# Add test targets
add_test(NAME unit_tests COMMAND oaos_test_runner --gtest_filter="Unit*")
add_test(NAME integration_tests COMMAND oaos_test_runner --gtest_filter="Integration*")
add_test(NAME system_tests COMMAND oaos_test_runner --gtest_filter="System*")
add_test(NAME security_tests COMMAND oaos_security_test_runner)
add_test(NAME performance_tests COMMAND oaos_benchmark_runner)

# Install test executables
install(TARGETS oaos_test_runner oaos_benchmark_runner oaos_security_test_runner
    RUNTIME DESTINATION bin/tests
)