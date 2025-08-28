#include "oaos/ui_framework.h"
#include <iostream>
#include <cassert>
#include <cmath>

#define TEST(name) void test_##name()
#define RUN_TEST(name) do { \
    std::cout << "Running " #name "... "; \
    test_##name(); \
    std::cout << "PASSED" << std::endl; \
} while(0)

#define ASSERT_NOT_NULL(ptr) assert((ptr) != nullptr)
#define ASSERT_EQ(expected, actual) assert((expected) == (actual))
#define ASSERT_FLOAT_EQ(expected, actual) assert(std::abs((expected) - (actual)) < 0.001f)

TEST(theme_creation) {
    ui_theme_t* light_theme = ui_theme_create(UI_THEME_LIGHT);
    ASSERT_NOT_NULL(light_theme);
    
    ui_theme_t* dark_theme = ui_theme_create(UI_THEME_DARK);
    ASSERT_NOT_NULL(dark_theme);
    
    ui_theme_t* auto_theme = ui_theme_create(UI_THEME_AUTO);
    ASSERT_NOT_NULL(auto_theme);
    
    ui_theme_destroy(light_theme);
    ui_theme_destroy(dark_theme);
    ui_theme_destroy(auto_theme);
}

TEST(theme_colors) {
    ui_theme_t* theme = ui_theme_create(UI_THEME_LIGHT);
    ASSERT_NOT_NULL(theme);
    
    // Test getting predefined colors
    ui_color_t primary = ui_theme_get_color(theme, "primary");
    ui_color_t surface = ui_theme_get_color(theme, "surface");
    ui_color_t background = ui_theme_get_color(theme, "background");
    
    // Colors should have valid alpha values
    ASSERT_FLOAT_EQ(1.0f, primary.a);
    ASSERT_FLOAT_EQ(1.0f, surface.a);
    ASSERT_FLOAT_EQ(1.0f, background.a);
    
    ui_theme_destroy(theme);
}

TEST(theme_color_modification) {
    ui_theme_t* theme = ui_theme_create(UI_THEME_LIGHT);
    ASSERT_NOT_NULL(theme);
    
    // Set custom color
    ui_color_t custom_color = {0.5f, 0.3f, 0.8f, 1.0f};
    ui_theme_set_color(theme, "custom_primary", custom_color);
    
    // Retrieve and verify
    ui_color_t retrieved = ui_theme_get_color(theme, "custom_primary");
    ASSERT_FLOAT_EQ(custom_color.r, retrieved.r);
    ASSERT_FLOAT_EQ(custom_color.g, retrieved.g);
    ASSERT_FLOAT_EQ(custom_color.b, retrieved.b);
    ASSERT_FLOAT_EQ(custom_color.a, retrieved.a);
    
    ui_theme_destroy(theme);
}

TEST(theme_application) {
    ui_context_t* context = ui_context_create(800, 600);
    ASSERT_NOT_NULL(context);
    
    ui_theme_t* theme = ui_theme_create(UI_THEME_DARK);
    ASSERT_NOT_NULL(theme);
    
    // Apply theme to context
    ui_theme_apply(context, theme);
    
    ui_theme_destroy(theme);
    ui_context_destroy(context);
}

TEST(light_vs_dark_themes) {
    ui_theme_t* light_theme = ui_theme_create(UI_THEME_LIGHT);
    ui_theme_t* dark_theme = ui_theme_create(UI_THEME_DARK);
    
    ASSERT_NOT_NULL(light_theme);
    ASSERT_NOT_NULL(dark_theme);
    
    // Get background colors
    ui_color_t light_bg = ui_theme_get_color(light_theme, "background");
    ui_color_t dark_bg = ui_theme_get_color(dark_theme, "background");
    
    // Light theme should have lighter background than dark theme
    float light_luminance = 0.299f * light_bg.r + 0.587f * light_bg.g + 0.114f * light_bg.b;
    float dark_luminance = 0.299f * dark_bg.r + 0.587f * dark_bg.g + 0.114f * dark_bg.b;
    
    assert(light_luminance > dark_luminance);
    
    ui_theme_destroy(light_theme);
    ui_theme_destroy(dark_theme);
}

TEST(theme_color_consistency) {
    ui_theme_t* theme = ui_theme_create(UI_THEME_LIGHT);
    ASSERT_NOT_NULL(theme);
    
    // Test that all standard colors are available
    const char* standard_colors[] = {
        "primary", "on_primary",
        "secondary", "on_secondary",
        "surface", "on_surface",
        "background", "on_background",
        "error", "on_error",
        "outline"
    };
    
    for (const char* color_name : standard_colors) {
        ui_color_t color = ui_theme_get_color(theme, color_name);
        // All colors should have valid alpha
        ASSERT_FLOAT_EQ(1.0f, color.a);
    }
    
    ui_theme_destroy(theme);
}

int main() {
    std::cout << "Running Theme Tests" << std::endl;
    
    // Initialize framework for tests
    if (ui_framework_init(UI_GRAPHICS_OPENGL_ES) != 0) {
        std::cerr << "Failed to initialize UI framework" << std::endl;
        return 1;
    }
    
    try {
        RUN_TEST(theme_creation);
        RUN_TEST(theme_colors);
        RUN_TEST(theme_color_modification);
        RUN_TEST(theme_application);
        RUN_TEST(light_vs_dark_themes);
        RUN_TEST(theme_color_consistency);
        
        std::cout << "\nAll theme tests passed!" << std::endl;
    } catch (...) {
        std::cerr << "Theme test failed" << std::endl;
        ui_framework_cleanup();
        return 1;
    }
    
    ui_framework_cleanup();
    return 0;
}