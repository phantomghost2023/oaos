# UI Framework Tools
cmake_minimum_required(VERSION 3.16)

# UI Framework Demo
add_executable(ui_demo ui_demo.cpp)
target_link_libraries(ui_demo oaos_ui_framework)

# Theme Editor
add_executable(theme_editor theme_editor.cpp)
target_link_libraries(theme_editor oaos_ui_framework)

# Accessibility Test Tool
add_executable(accessibility_test accessibility_test.cpp)
target_link_libraries(accessibility_test oaos_ui_framework)

# Install tools
install(TARGETS ui_demo theme_editor accessibility_test
    RUNTIME DESTINATION bin
)