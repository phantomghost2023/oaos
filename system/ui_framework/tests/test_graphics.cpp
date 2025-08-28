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

TEST(graphics_backend_initialization) {
    // Test OpenGL ES backend
    int result = ui_framework_init(UI_GRAPHICS_OPENGL_ES);
    ASSERT_EQ(0, result);
    ui_framework_cleanup();
    
    // Test Vulkan backend
    result = ui_framework_init(UI_GRAPHICS_VULKAN);
    ASSERT_EQ(0, result);
    ui_framework_cleanup();
}

TEST(context_rendering) {
    ui_framework_init(UI_GRAPHICS_OPENGL_ES);
    
    ui_context_t* context = ui_context_create(800, 600);
    ASSERT_NOT_NULL(context);
    
    // Test basic rendering (should not crash)
    ui_context_render(context);
    ui_context_render(context);
    ui_context_render(context);
    
    ui_context_destroy(context);
    ui_framework_cleanup();
}

TEST(rendering_with_widgets) {
    ui_framework_init(UI_GRAPHICS_OPENGL_ES);
    
    ui_context_t* context = ui_context_create(800, 600);
    ASSERT_NOT_NULL(context);
    
    // Create some widgets to render
    ui_widget_t* button = ui_button_create("Render Test");
    ui_widget_t* card = ui_card_create();
    ui_widget_t* text_field = ui_text_field_create("Test input");
    
    ASSERT_NOT_NULL(button);
    ASSERT_NOT_NULL(card);
    ASSERT_NOT_NULL(text_field);
    
    // Set bounds for widgets
    ui_rect_t button_bounds = {10, 10, 100, 40};
    ui_rect_t card_bounds = {10, 60, 200, 100};
    ui_rect_t field_bounds = {10, 170, 150, 30};
    
    ui_widget_set_bounds(button, &button_bounds);
    ui_widget_set_bounds(card, &card_bounds);
    ui_widget_set_bounds(text_field, &field_bounds);
    
    // Test rendering with widgets (should not crash)
    ui_context_render(context);
    
    ui_widget_destroy(button);
    ui_widget_destroy(card);
    ui_widget_destroy(text_field);
    ui_context_destroy(context);
    ui_framework_cleanup();
}

TEST(rendering_with_themes) {
    ui_framework_init(UI_GRAPHICS_OPENGL_ES);
    
    ui_context_t* context = ui_context_create(800, 600);
    ASSERT_NOT_NULL(context);
    
    // Test rendering with different themes
    ui_theme_t* light_theme = ui_theme_create(UI_THEME_LIGHT);
    ui_theme_t* dark_theme = ui_theme_create(UI_THEME_DARK);
    
    ASSERT_NOT_NULL(light_theme);
    ASSERT_NOT_NULL(dark_theme);
    
    // Render with light theme
    ui_theme_apply(context, light_theme);
    ui_context_render(context);
    
    // Render with dark theme
    ui_theme_apply(context, dark_theme);
    ui_context_render(context);
    
    ui_theme_destroy(light_theme);
    ui_theme_destroy(dark_theme);
    ui_context_destroy(context);
    ui_framework_cleanup();
}

TEST(multiple_contexts) {
    ui_framework_init(UI_GRAPHICS_OPENGL_ES);
    
    // Create multiple contexts
    ui_context_t* context1 = ui_context_create(800, 600);
    ui_context_t* context2 = ui_context_create(1024, 768);
    ui_context_t* context3 = ui_context_create(640, 480);
    
    ASSERT_NOT_NULL(context1);
    ASSERT_NOT_NULL(context2);
    ASSERT_NOT_NULL(context3);
    
    // Test rendering all contexts
    ui_context_render(context1);
    ui_context_render(context2);
    ui_context_render(context3);
    
    ui_context_destroy(context1);
    ui_context_destroy(context2);
    ui_context_destroy(context3);
    ui_framework_cleanup();
}

TEST(rendering_performance) {
    ui_framework_init(UI_GRAPHICS_OPENGL_ES);
    
    ui_context_t* context = ui_context_create(800, 600);
    ASSERT_NOT_NULL(context);
    
    // Create many widgets to test performance
    const int widget_count = 50;
    ui_widget_t* widgets[widget_count];
    
    for (int i = 0; i < widget_count; ++i) {
        widgets[i] = ui_button_create("Button");
        ASSERT_NOT_NULL(widgets[i]);
        
        ui_rect_t bounds = {
            (i % 10) * 80,
            (i / 10) * 50,
            70, 40
        };
        ui_widget_set_bounds(widgets[i], &bounds);
    }
    
    // Render multiple frames
    for (int frame = 0; frame < 10; ++frame) {
        ui_context_render(context);
    }
    
    // Cleanup
    for (int i = 0; i < widget_count; ++i) {
        ui_widget_destroy(widgets[i]);
    }
    
    ui_context_destroy(context);
    ui_framework_cleanup();
}

TEST(graphics_error_handling) {
    // Test initialization with invalid parameters (if any)
    // Most graphics APIs will handle invalid parameters gracefully
    
    ui_framework_init(UI_GRAPHICS_OPENGL_ES);
    
    // Test rendering with null context (should be handled gracefully)
    ui_context_render(nullptr);
    
    ui_framework_cleanup();
}

int main() {
    std::cout << "Running Graphics Tests" << std::endl;
    
    try {
        RUN_TEST(graphics_backend_initialization);
        RUN_TEST(context_rendering);
        RUN_TEST(rendering_with_widgets);
        RUN_TEST(rendering_with_themes);
        RUN_TEST(multiple_contexts);
        RUN_TEST(rendering_performance);
        RUN_TEST(graphics_error_handling);
        
        std::cout << "\nAll graphics tests passed!" << std::endl;
    } catch (...) {
        std::cerr << "Graphics test failed" << std::endl;
        return 1;
    }
    
    return 0;
}