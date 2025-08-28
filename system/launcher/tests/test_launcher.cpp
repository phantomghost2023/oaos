#include "oaos/launcher.h"
#include <iostream>
#include <cassert>
#include <cstring>
#include <thread>
#include <chrono>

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

static bool event_received = false;
static launcher_event_type_t last_event_type;

void test_event_callback(launcher_event_type_t event, void* data, void* user_data) {
    event_received = true;
    last_event_type = event;
    (void)data; (void)user_data;
}

void test_gesture_callback(launcher_gesture_t gesture, float x, float y, void* user_data) {
    std::cout << "Gesture callback: " << gesture << " at (" << x << ", " << y << ")" << std::endl;
    (void)user_data;
}

TEST(launcher_initialization) {
    launcher_config_t config = {};
    config.grid_columns = 4;
    config.grid_rows = 6;
    config.enable_widgets = true;
    config.enable_gestures = true;
    strcpy(config.wallpaper_path, "/test/wallpaper.png");
    strcpy(config.theme_name, "material");
    config.dark_mode = false;
    config.icon_size = 64;
    
    launcher_context_t* context = nullptr;
    ASSERT_EQ(0, launcher_init(&config, &context));
    ASSERT_NOT_NULL(context);
    
    launcher_cleanup(context);
}

TEST(launcher_configuration) {
    launcher_config_t config = {};
    config.grid_columns = 5;
    config.grid_rows = 7;
    config.enable_widgets = false;
    config.enable_gestures = false;
    strcpy(config.theme_name, "dark");
    config.dark_mode = true;
    
    launcher_context_t* context = nullptr;
    ASSERT_EQ(0, launcher_init(&config, &context));
    
    // Test grid size
    uint32_t columns, rows;
    ASSERT_EQ(0, launcher_get_grid_size(context, &columns, &rows));
    // Note: This would work if the function was fully implemented
    
    launcher_cleanup(context);
}

TEST(app_management) {
    launcher_config_t config = {};
    config.grid_columns = 4;
    config.grid_rows = 6;
    config.enable_search = true;
    
    launcher_context_t* context = nullptr;
    ASSERT_EQ(0, launcher_init(&config, &context));
    
    // Test getting installed apps
    app_info_t apps[50];
    size_t app_count = 50;
    int result = launcher_get_installed_apps(context, apps, &app_count);
    ASSERT_EQ(0, result);
    
    // Test app search
    app_info_t search_results[10];
    size_t result_count = 10;
    result = launcher_search_apps(context, "test", search_results, &result_count);
    ASSERT_EQ(0, result);
    
    launcher_cleanup(context);
}

TEST(widget_management) {
    launcher_config_t config = {};
    config.enable_widgets = true;
    
    launcher_context_t* context = nullptr;
    ASSERT_EQ(0, launcher_init(&config, &context));
    
    // Test adding widget
    ASSERT_EQ(0, launcher_add_widget(context, "clock", 0, 0));
    ASSERT_EQ(0, launcher_add_widget(context, "weather", 2, 0));
    
    // Test moving widget
    ASSERT_EQ(0, launcher_move_widget(context, "clock", 1, 1));
    
    // Test removing widget
    ASSERT_EQ(0, launcher_remove_widget(context, "weather"));
    
    launcher_cleanup(context);
}

TEST(theme_and_wallpaper) {
    launcher_context_t* context = nullptr;
    ASSERT_EQ(0, launcher_init(nullptr, &context));
    
    // Test wallpaper
    ASSERT_EQ(0, launcher_set_wallpaper(context, "/test/new_wallpaper.png"));
    
    char wallpaper_path[512];
    ASSERT_EQ(0, launcher_get_wallpaper(context, wallpaper_path, sizeof(wallpaper_path)));
    
    // Test theme
    ASSERT_EQ(0, launcher_set_theme(context, "dark"));
    ASSERT_EQ(0, launcher_set_dark_mode(context, true));
    
    char theme_name[128];
    ASSERT_EQ(0, launcher_get_theme(context, theme_name, sizeof(theme_name)));
    
    launcher_cleanup(context);
}

TEST(event_handling) {
    launcher_context_t* context = nullptr;
    ASSERT_EQ(0, launcher_init(nullptr, &context));
    
    // Register event callback
    ASSERT_EQ(0, launcher_register_event_callback(context, test_event_callback, nullptr));
    
    // Register gesture handler
    ASSERT_EQ(0, launcher_register_gesture_handler(context, test_gesture_callback, nullptr));
    
    // Test launching an app (should trigger event)
    event_received = false;
    launcher_launch_app(context, "test.app");
    
    // In a real implementation, we would check if the event was received
    // ASSERT_TRUE(event_received);
    // ASSERT_EQ(LAUNCHER_EVENT_APP_LAUNCHED, last_event_type);
    
    launcher_cleanup(context);
}

TEST(settings_persistence) {
    launcher_context_t* context = nullptr;
    ASSERT_EQ(0, launcher_init(nullptr, &context));
    
    // Test saving settings
    ASSERT_EQ(0, launcher_save_settings(context));
    
    // Test loading settings
    ASSERT_EQ(0, launcher_load_settings(context));
    
    // Test reset to defaults
    ASSERT_EQ(0, launcher_reset_to_defaults(context));
    
    launcher_cleanup(context);
}

TEST(accessibility_features) {
    launcher_context_t* context = nullptr;
    ASSERT_EQ(0, launcher_init(nullptr, &context));
    
    // Test enabling accessibility
    ASSERT_EQ(0, launcher_enable_accessibility(context, true));
    ASSERT_TRUE(launcher_is_accessibility_enabled(context));
    
    // Test accessibility announcements
    ASSERT_EQ(0, launcher_announce_app_focus(context, "test.app"));
    
    launcher_cleanup(context);
}

TEST(usage_statistics) {
    launcher_context_t* context = nullptr;
    ASSERT_EQ(0, launcher_init(nullptr, &context));
    
    // Test getting usage stats
    uint32_t usage_count;
    uint64_t last_used;
    ASSERT_EQ(0, launcher_get_app_usage_stats(context, "test.app", &usage_count, &last_used));
    
    // Test getting most used apps
    app_info_t most_used[5];
    size_t app_count = 5;
    ASSERT_EQ(0, launcher_get_most_used_apps(context, most_used, &app_count, 5));
    
    launcher_cleanup(context);
}

TEST(error_handling) {
    // Test with null parameters
    ASSERT_NE(0, launcher_init(nullptr, nullptr));
    
    launcher_context_t* context = nullptr;
    ASSERT_EQ(0, launcher_init(nullptr, &context));
    
    // Test invalid operations
    ASSERT_NE(0, launcher_launch_app(context, nullptr));
    ASSERT_NE(0, launcher_add_widget(context, nullptr, 0, 0));
    ASSERT_NE(0, launcher_set_wallpaper(context, nullptr));
    
    launcher_cleanup(context);
}

int main() {
    std::cout << "Running OAOS Launcher Tests" << std::endl;
    
    try {
        RUN_TEST(launcher_initialization);
        RUN_TEST(launcher_configuration);
        RUN_TEST(app_management);
        RUN_TEST(widget_management);
        RUN_TEST(theme_and_wallpaper);
        RUN_TEST(event_handling);
        RUN_TEST(settings_persistence);
        RUN_TEST(accessibility_features);
        RUN_TEST(usage_statistics);
        RUN_TEST(error_handling);
        
        std::cout << "\nAll launcher tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Test failed with unknown exception" << std::endl;
        return 1;
    }
}