# Launcher Tests
cmake_minimum_required(VERSION 3.16)

# Find test framework
enable_testing()

# Test sources
set(TEST_SOURCES
    test_launcher.cpp
    test_application_manager.cpp
    test_home_screen.cpp
    test_widgets.cpp
)

# Create test executable
add_executable(launcher_tests ${TEST_SOURCES})
target_link_libraries(launcher_tests oaos_launcher)

# Add tests
add_test(NAME launcher_tests COMMAND launcher_tests)

# Individual test executables for easier debugging
add_executable(test_launcher_only test_launcher.cpp)
target_link_libraries(test_launcher_only oaos_launcher)

add_executable(test_widgets_only test_widgets.cpp)
target_link_libraries(test_widgets_only oaos_launcher)