# UI Framework Tests
cmake_minimum_required(VERSION 3.16)

# Find test framework (using simple C++ tests for now)
enable_testing()

# Test sources
set(TEST_SOURCES
    test_ui_framework.cpp
    test_widgets.cpp
    test_themes.cpp
    test_accessibility.cpp
    test_graphics.cpp
)

# Create test executable
add_executable(ui_framework_tests ${TEST_SOURCES})
target_link_libraries(ui_framework_tests oaos_ui_framework)

# Add tests
add_test(NAME ui_framework_tests COMMAND ui_framework_tests)

# Individual test executables for easier debugging
add_executable(test_widgets_only test_widgets.cpp)
target_link_libraries(test_widgets_only oaos_ui_framework)

add_executable(test_themes_only test_themes.cpp)
target_link_libraries(test_themes_only oaos_ui_framework)

add_executable(test_accessibility_only test_accessibility.cpp)
target_link_libraries(test_accessibility_only oaos_ui_framework)