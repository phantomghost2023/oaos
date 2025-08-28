#include "oaos/ui_framework.h"
#include <iostream>
#include <cassert>

#define TEST(name) void test_##name()
#define RUN_TEST(name) do { \
    std::cout << "Running " #name "... "; \
    test_##name(); \
    std::cout << "PASSED" << std::endl; \
} while(0)

#define ASSERT_NOT_NULL(ptr) assert((ptr) != nullptr)
#define ASSERT_EQ(expected, actual) assert((expected) == (actual))

TEST(accessibility_initialization) {
    int result = ui_accessibility_init();
    ASSERT_EQ(0, result);
    
    ui_accessibility_cleanup();
}

TEST(screen_reader_status) {
    ui_accessibility_init();
    
    // Test screen reader status query
    bool enabled = ui_accessibility_is_screen_reader_enabled();
    // Should return a valid boolean (may be false by default)
    (void)enabled; // Suppress unused variable warning
    
    ui_accessibility_cleanup();
}

TEST(accessibility_announcements) {
    ui_accessibility_init();
    
    // Test basic announcements (should not crash)
    ui_accessibility_announce("Test announcement");
    ui_accessibility_announce("Another test message");
    ui_accessibility_announce("");  // Empty string should be handled gracefully
    
    ui_accessibility_cleanup();
}

TEST(widget_accessibility_labels) {
    ui_accessibility_init();
    
    ui_widget_t* button = ui_button_create("Test Button");
    ASSERT_NOT_NULL(button);
    
    // Test setting accessibility properties
    ui_widget_set_accessibility_label(button, "Test button for accessibility");
    ui_widget_set_accessibility_hint(button, "This button performs a test action");
    
    ui_widget_t* text_field = ui_text_field_create("Enter text");
    ASSERT_NOT_NULL(text_field);
    
    ui_widget_set_accessibility_label(text_field, "Text input field");
    ui_widget_set_accessibility_hint(text_field, "Type your message here");
    
    // Test with null values (should be handled gracefully)
    ui_widget_set_accessibility_label(button, nullptr);
    ui_widget_set_accessibility_hint(button, nullptr);
    
    ui_widget_destroy(button);
    ui_widget_destroy(text_field);
    
    ui_accessibility_cleanup();
}

TEST(accessibility_with_different_widgets) {
    ui_accessibility_init();
    
    // Test accessibility with various widget types
    ui_widget_t* button = ui_button_create("Button");
    ui_widget_t* card = ui_card_create();
    ui_widget_t* text_field = ui_text_field_create("Input");
    ui_widget_t* container = ui_widget_create(UI_WIDGET_CONTAINER);
    
    ASSERT_NOT_NULL(button);
    ASSERT_NOT_NULL(card);
    ASSERT_NOT_NULL(text_field);
    ASSERT_NOT_NULL(container);
    
    // Set accessibility labels for all widgets
    ui_widget_set_accessibility_label(button, "Action button");
    ui_widget_set_accessibility_label(card, "Information card");
    ui_widget_set_accessibility_label(text_field, "Text input");
    ui_widget_set_accessibility_label(container, "Widget container");
    
    // Set hints
    ui_widget_set_accessibility_hint(button, "Tap to perform action");
    ui_widget_set_accessibility_hint(card, "Contains important information");
    ui_widget_set_accessibility_hint(text_field, "Enter your text");
    ui_widget_set_accessibility_hint(container, "Contains multiple widgets");
    
    ui_widget_destroy(button);
    ui_widget_destroy(card);
    ui_widget_destroy(text_field);
    ui_widget_destroy(container);
    
    ui_accessibility_cleanup();
}

TEST(accessibility_with_themes) {
    ui_accessibility_init();
    
    ui_context_t* context = ui_context_create(800, 600);
    ASSERT_NOT_NULL(context);
    
    // Test accessibility with different themes
    ui_theme_t* light_theme = ui_theme_create(UI_THEME_LIGHT);
    ui_theme_t* dark_theme = ui_theme_create(UI_THEME_DARK);
    
    ASSERT_NOT_NULL(light_theme);
    ASSERT_NOT_NULL(dark_theme);
    
    // Apply themes and make announcements
    ui_theme_apply(context, light_theme);
    ui_accessibility_announce("Light theme applied");
    
    ui_theme_apply(context, dark_theme);
    ui_accessibility_announce("Dark theme applied for better contrast");
    
    ui_theme_destroy(light_theme);
    ui_theme_destroy(dark_theme);
    ui_context_destroy(context);
    
    ui_accessibility_cleanup();
}

TEST(accessibility_edge_cases) {
    ui_accessibility_init();
    
    // Test with null parameters (should not crash)
    ui_accessibility_announce(nullptr);
    ui_widget_set_accessibility_label(nullptr, "Label");
    ui_widget_set_accessibility_hint(nullptr, "Hint");
    
    // Test with very long strings
    const char* long_text = "This is a very long accessibility announcement that should be handled properly by the screen reader system even though it contains many words and might exceed typical buffer sizes used in text-to-speech systems.";
    ui_accessibility_announce(long_text);
    
    ui_widget_t* widget = ui_button_create("Test");
    if (widget) {
        ui_widget_set_accessibility_label(widget, long_text);
        ui_widget_set_accessibility_hint(widget, long_text);
        ui_widget_destroy(widget);
    }
    
    ui_accessibility_cleanup();
}

int main() {
    std::cout << "Running Accessibility Tests" << std::endl;
    
    // Initialize framework for tests
    if (ui_framework_init(UI_GRAPHICS_OPENGL_ES) != 0) {
        std::cerr << "Failed to initialize UI framework" << std::endl;
        return 1;
    }
    
    try {
        RUN_TEST(accessibility_initialization);
        RUN_TEST(screen_reader_status);
        RUN_TEST(accessibility_announcements);
        RUN_TEST(widget_accessibility_labels);
        RUN_TEST(accessibility_with_different_widgets);
        RUN_TEST(accessibility_with_themes);
        RUN_TEST(accessibility_edge_cases);
        
        std::cout << "\nAll accessibility tests passed!" << std::endl;
    } catch (...) {
        std::cerr << "Accessibility test failed" << std::endl;
        ui_framework_cleanup();
        return 1;
    }
    
    ui_framework_cleanup();
    return 0;
}