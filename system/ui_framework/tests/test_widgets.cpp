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

static bool event_received = false;
static void test_event_callback(const ui_event_t* event, void* user_data) {
    event_received = true;
    (void)event; // Suppress unused parameter warning
    (void)user_data;
}

TEST(button_widget) {
    ui_widget_t* button = ui_button_create("Test Button");
    ASSERT_NOT_NULL(button);
    
    // Test button styles
    ui_button_set_style(button, "filled");
    ui_button_set_style(button, "outlined");
    ui_button_set_style(button, "text");
    
    // Test event callback
    ui_widget_set_event_callback(button, test_event_callback, nullptr);
    
    ui_widget_destroy(button);
}

TEST(text_field_widget) {
    ui_widget_t* text_field = ui_text_field_create("Enter text");
    ASSERT_NOT_NULL(text_field);
    
    ui_widget_set_accessibility_label(text_field, "Text input");
    ui_widget_set_accessibility_hint(text_field, "Enter your text here");
    
    ui_widget_destroy(text_field);
}

TEST(card_widget) {
    ui_widget_t* card = ui_card_create();
    ASSERT_NOT_NULL(card);
    
    ui_card_set_elevation(card, 1.0f);
    ui_card_set_elevation(card, 5.0f);
    
    ui_widget_destroy(card);
}

TEST(container_widget) {
    ui_widget_t* container = ui_widget_create(UI_WIDGET_CONTAINER);
    ASSERT_NOT_NULL(container);
    
    // Test layout configurations
    ui_layout_linear(container, true);
    ui_layout_linear(container, false);
    ui_layout_grid(container, 3, 2);
    ui_layout_flex(container);
    
    ui_widget_destroy(container);
}

TEST(widget_bounds) {
    ui_widget_t* widget = ui_widget_create(UI_WIDGET_BUTTON);
    ASSERT_NOT_NULL(widget);
    
    ui_rect_t bounds = {10, 20, 100, 50};
    ui_widget_set_bounds(widget, &bounds);
    
    ui_rect_t new_bounds = {50, 100, 200, 75};
    ui_widget_set_bounds(widget, &new_bounds);
    
    ui_widget_destroy(widget);
}

TEST(widget_visibility) {
    ui_widget_t* widget = ui_widget_create(UI_WIDGET_BUTTON);
    ASSERT_NOT_NULL(widget);
    
    ui_widget_set_visible(widget, true);
    ui_widget_set_visible(widget, false);
    ui_widget_set_visible(widget, true);
    
    ui_widget_destroy(widget);
}

TEST(widget_enabled_state) {
    ui_widget_t* widget = ui_widget_create(UI_WIDGET_BUTTON);
    ASSERT_NOT_NULL(widget);
    
    ui_widget_set_enabled(widget, true);
    ui_widget_set_enabled(widget, false);
    ui_widget_set_enabled(widget, true);
    
    ui_widget_destroy(widget);
}

int main() {
    std::cout << "Running Widget Tests" << std::endl;
    
    // Initialize framework for tests
    if (ui_framework_init(UI_GRAPHICS_OPENGL_ES) != 0) {
        std::cerr << "Failed to initialize UI framework" << std::endl;
        return 1;
    }
    
    try {
        RUN_TEST(button_widget);
        RUN_TEST(text_field_widget);
        RUN_TEST(card_widget);
        RUN_TEST(container_widget);
        RUN_TEST(widget_bounds);
        RUN_TEST(widget_visibility);
        RUN_TEST(widget_enabled_state);
        
        std::cout << "\nAll widget tests passed!" << std::endl;
    } catch (...) {
        std::cerr << "Widget test failed" << std::endl;
        ui_framework_cleanup();
        return 1;
    }
    
    ui_framework_cleanup();
    return 0;
}