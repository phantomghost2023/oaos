#include "oaos/ui_framework.h"
#include <iostream>
#include <cassert>
#include <cstring>

// Simple test framework
#define TEST(name) void test_##name()
#define RUN_TEST(name) do { \
    std::cout << "Running " #name "... "; \
    test_##name(); \
    std::cout << "PASSED" << std::endl; \
} while(0)

#define ASSERT_TRUE(condition) assert(condition)
#define ASSERT_FALSE(condition) assert(!(condition))
#define ASSERT_EQ(expected, actual) assert((expected) == (actual))
#define ASSERT_NE(expected, actual) assert((expected) != (actual))
#define ASSERT_NOT_NULL(ptr) assert((ptr) != nullptr)
#define ASSERT_NULL(ptr) assert((ptr) == nullptr)

TEST(framework_initialization) {
    // Test framework initialization with different backends
    ASSERT_EQ(0, ui_framework_init(UI_GRAPHICS_OPENGL_ES));
    ui_framework_cleanup();
    
    ASSERT_EQ(0, ui_framework_init(UI_GRAPHICS_VULKAN));
    ui_framework_cleanup();
}

TEST(context_creation) {
    ASSERT_EQ(0, ui_framework_init(UI_GRAPHICS_OPENGL_ES));
    
    // Test context creation
    ui_context_t* context = ui_context_create(800, 600);
    ASSERT_NOT_NULL(context);
    
    // Test context destruction
    ui_context_destroy(context);
    
    ui_framework_cleanup();
}

TEST(widget_creation_and_destruction) {
    ASSERT_EQ(0, ui_framework_init(UI_GRAPHICS_OPENGL_ES));
    
    // Test creating different widget types
    ui_widget_t* button = ui_widget_create(UI_WIDGET_BUTTON);
    ASSERT_NOT_NULL(button);
    
    ui_widget_t* text = ui_widget_create(UI_WIDGET_TEXT);
    ASSERT_NOT_NULL(text);
    
    ui_widget_t* input = ui_widget_create(UI_WIDGET_INPUT);
    ASSERT_NOT_NULL(input);
    
    ui_widget_t* container = ui_widget_create(UI_WIDGET_CONTAINER);
    ASSERT_NOT_NULL(container);
    
    ui_widget_t* list = ui_widget_create(UI_WIDGET_LIST);
    ASSERT_NOT_NULL(list);
    
    ui_widget_t* card = ui_widget_create(UI_WIDGET_CARD);
    ASSERT_NOT_NULL(card);
    
    // Test widget destruction
    ui_widget_destroy(button);
    ui_widget_destroy(text);
    ui_widget_destroy(input);
    ui_widget_destroy(container);
    ui_widget_destroy(list);
    ui_widget_destroy(card);
    
    ui_framework_cleanup();
}

TEST(widget_properties) {
    ASSERT_EQ(0, ui_framework_init(UI_GRAPHICS_OPENGL_ES));
    
    ui_widget_t* widget = ui_widget_create(UI_WIDGET_BUTTON);
    ASSERT_NOT_NULL(widget);
    
    // Test bounds setting
    ui_rect_t bounds = {10, 20, 100, 50};
    ui_widget_set_bounds(widget, &bounds);
    
    // Test visibility
    ui_widget_set_visible(widget, false);
    ui_widget_set_visible(widget, true);
    
    // Test enabled state
    ui_widget_set_enabled(widget, false);
    ui_widget_set_enabled(widget, true);
    
    ui_widget_destroy(widget);
    ui_framework_cleanup();
}

TEST(widget_hierarchy) {
    ASSERT_EQ(0, ui_framework_init(UI_GRAPHICS_OPENGL_ES));
    
    ui_widget_t* parent = ui_widget_create(UI_WIDGET_CONTAINER);
    ui_widget_t* child1 = ui_widget_create(UI_WIDGET_BUTTON);
    ui_widget_t* child2 = ui_widget_create(UI_WIDGET_TEXT);
    
    ASSERT_NOT_NULL(parent);
    ASSERT_NOT_NULL(child1);
    ASSERT_NOT_NULL(child2);
    
    // Test adding children
    ui_widget_add_child(parent, child1);
    ui_widget_add_child(parent, child2);
    
    // Cleanup
    ui_widget_destroy(child1);
    ui_widget_destroy(child2);
    ui_widget_destroy(parent);
    
    ui_framework_cleanup();
}

TEST(material_components) {
    ASSERT_EQ(0, ui_framework_init(UI_GRAPHICS_OPENGL_ES));
    
    // Test Material button creation
    ui_widget_t* button = ui_button_create("Test Button");
    ASSERT_NOT_NULL(button);
    
    // Test button styles
    ui_button_set_style(button, "filled");
    ui_button_set_style(button, "outlined");
    ui_button_set_style(button, "text");
    ui_button_set_style(button, "elevated");
    ui_button_set_style(button, "tonal");
    
    // Test Material card creation
    ui_widget_t* card = ui_card_create();
    ASSERT_NOT_NULL(card);
    ui_card_set_elevation(card, 2.0f);
    
    // Test Material text field creation
    ui_widget_t* text_field = ui_text_field_create("Hint text");
    ASSERT_NOT_NULL(text_field);
    
    // Cleanup
    ui_widget_destroy(button);
    ui_widget_destroy(card);
    ui_widget_destroy(text_field);
    
    ui_framework_cleanup();
}

TEST(theme_system) {
    ASSERT_EQ(0, ui_framework_init(UI_GRAPHICS_OPENGL_ES));
    
    ui_context_t* context = ui_context_create(800, 600);
    ASSERT_NOT_NULL(context);
    
    // Test theme creation
    ui_theme_t* light_theme = ui_theme_create(UI_THEME_LIGHT);
    ASSERT_NOT_NULL(light_theme);
    
    ui_theme_t* dark_theme = ui_theme_create(UI_THEME_DARK);
    ASSERT_NOT_NULL(dark_theme);
    
    ui_theme_t* auto_theme = ui_theme_create(UI_THEME_AUTO);
    ASSERT_NOT_NULL(auto_theme);
    
    // Test theme application
    ui_theme_apply(context, light_theme);
    ui_theme_apply(context, dark_theme);
    ui_theme_apply(context, auto_theme);
    
    // Test color access
    ui_color_t primary = ui_theme_get_color(light_theme, "primary");
    // Colors should have valid values (not all zeros)
    ASSERT_TRUE(primary.r > 0.0f || primary.g > 0.0f || primary.b > 0.0f);
    
    // Test color modification
    ui_color_t custom_color = {0.5f, 0.3f, 0.8f, 1.0f};
    ui_theme_set_color(light_theme, "custom", custom_color);
    ui_color_t retrieved = ui_theme_get_color(light_theme, "custom");
    ASSERT_EQ(custom_color.r, retrieved.r);
    ASSERT_EQ(custom_color.g, retrieved.g);
    ASSERT_EQ(custom_color.b, retrieved.b);
    ASSERT_EQ(custom_color.a, retrieved.a);
    
    // Cleanup
    ui_theme_destroy(light_theme);
    ui_theme_destroy(dark_theme);
    ui_theme_destroy(auto_theme);
    ui_context_destroy(context);
    
    ui_framework_cleanup();
}

TEST(layout_system) {
    ASSERT_EQ(0, ui_framework_init(UI_GRAPHICS_OPENGL_ES));
    
    ui_widget_t* container = ui_widget_create(UI_WIDGET_CONTAINER);
    ASSERT_NOT_NULL(container);
    
    // Test different layout types
    ui_layout_linear(container, true);  // Vertical
    ui_layout_linear(container, false); // Horizontal
    ui_layout_grid(container, 2, 2);
    ui_layout_flex(container);
    
    ui_widget_destroy(container);
    ui_framework_cleanup();
}

TEST(accessibility_system) {
    ASSERT_EQ(0, ui_framework_init(UI_GRAPHICS_OPENGL_ES));
    ASSERT_EQ(0, ui_accessibility_init());
    
    // Test accessibility announcements
    ui_accessibility_announce("Test announcement");
    
    // Test widget accessibility properties
    ui_widget_t* button = ui_button_create("Accessible Button");
    ASSERT_NOT_NULL(button);
    
    ui_widget_set_accessibility_label(button, "Test button");
    ui_widget_set_accessibility_hint(button, "This is a test button");
    
    // Test screen reader status
    bool screen_reader_enabled = ui_accessibility_is_screen_reader_enabled();
    // Should return a valid boolean (implementation may vary)
    (void)screen_reader_enabled; // Suppress unused variable warning
    
    ui_widget_destroy(button);
    ui_accessibility_cleanup();
    ui_framework_cleanup();
}

TEST(rendering_system) {
    ASSERT_EQ(0, ui_framework_init(UI_GRAPHICS_OPENGL_ES));
    
    ui_context_t* context = ui_context_create(800, 600);
    ASSERT_NOT_NULL(context);
    
    // Test basic rendering (should not crash)
    ui_context_render(context);
    
    ui_context_destroy(context);
    ui_framework_cleanup();
}

int main() {
    std::cout << "Running OAOS UI Framework Tests" << std::endl;
    
    try {
        RUN_TEST(framework_initialization);
        RUN_TEST(context_creation);
        RUN_TEST(widget_creation_and_destruction);
        RUN_TEST(widget_properties);
        RUN_TEST(widget_hierarchy);
        RUN_TEST(material_components);
        RUN_TEST(theme_system);
        RUN_TEST(layout_system);
        RUN_TEST(accessibility_system);
        RUN_TEST(rendering_system);
        
        std::cout << "\nAll tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Test failed with unknown exception" << std::endl;
        return 1;
    }
}