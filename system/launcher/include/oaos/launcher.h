#ifndef OAOS_LAUNCHER_H
#define OAOS_LAUNCHER_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
typedef struct launcher_context launcher_context_t;
typedef struct app_info app_info_t;
typedef struct widget_info widget_info_t;

// Application information
typedef struct app_info {
    char package_name[256];
    char display_name[128];
    char icon_path[512];
    char description[512];
    bool is_system_app;
    bool is_enabled;
    uint64_t install_time;
    uint64_t last_used;
    uint32_t usage_count;
    char category[64];
    char version[32];
} app_info_t;

// Widget information
typedef struct widget_info {
    char widget_id[128];
    char widget_name[128];
    char provider_package[256];
    uint32_t width;
    uint32_t height;
    uint32_t x_position;
    uint32_t y_position;
    bool is_resizable;
    bool is_enabled;
    void* widget_data;
} widget_info_t;

// Launcher configuration
typedef struct {
    uint32_t grid_columns;
    uint32_t grid_rows;
    bool enable_widgets;
    bool enable_gestures;
    bool enable_search;
    bool enable_categories;
    char wallpaper_path[512];
    char theme_name[128];
    bool dark_mode;
    uint32_t icon_size;
    uint32_t animation_duration;
} launcher_config_t;

// Gesture types
typedef enum {
    GESTURE_SWIPE_UP,
    GESTURE_SWIPE_DOWN,
    GESTURE_SWIPE_LEFT,
    GESTURE_SWIPE_RIGHT,
    GESTURE_PINCH_IN,
    GESTURE_PINCH_OUT,
    GESTURE_DOUBLE_TAP,
    GESTURE_LONG_PRESS
} launcher_gesture_t;

// Launcher events
typedef enum {
    LAUNCHER_EVENT_APP_LAUNCHED,
    LAUNCHER_EVENT_APP_INSTALLED,
    LAUNCHER_EVENT_APP_UNINSTALLED,
    LAUNCHER_EVENT_WIDGET_ADDED,
    LAUNCHER_EVENT_WIDGET_REMOVED,
    LAUNCHER_EVENT_WALLPAPER_CHANGED,
    LAUNCHER_EVENT_THEME_CHANGED
} launcher_event_type_t;

// Event callback types
typedef void (*launcher_event_callback_t)(launcher_event_type_t event, void* data, void* user_data);
typedef void (*gesture_callback_t)(launcher_gesture_t gesture, float x, float y, void* user_data);

// Launcher lifecycle
int launcher_init(const launcher_config_t* config, launcher_context_t** context);
void launcher_cleanup(launcher_context_t* context);
int launcher_run(launcher_context_t* context);
void launcher_stop(launcher_context_t* context);

// Application management
int launcher_get_installed_apps(launcher_context_t* context, app_info_t* apps, size_t* app_count);
int launcher_launch_app(launcher_context_t* context, const char* package_name);
int launcher_get_app_info(launcher_context_t* context, const char* package_name, app_info_t* app_info);
int launcher_search_apps(launcher_context_t* context, const char* query, app_info_t* results, size_t* result_count);

// Widget management
int launcher_get_available_widgets(launcher_context_t* context, widget_info_t* widgets, size_t* widget_count);
int launcher_add_widget(launcher_context_t* context, const char* widget_id, uint32_t x, uint32_t y);
int launcher_remove_widget(launcher_context_t* context, const char* widget_id);
int launcher_move_widget(launcher_context_t* context, const char* widget_id, uint32_t x, uint32_t y);
int launcher_resize_widget(launcher_context_t* context, const char* widget_id, uint32_t width, uint32_t height);

// Home screen management
int launcher_set_wallpaper(launcher_context_t* context, const char* wallpaper_path);
int launcher_get_wallpaper(launcher_context_t* context, char* wallpaper_path, size_t path_size);
int launcher_set_grid_size(launcher_context_t* context, uint32_t columns, uint32_t rows);
int launcher_get_grid_size(launcher_context_t* context, uint32_t* columns, uint32_t* rows);

// Theme management
int launcher_set_theme(launcher_context_t* context, const char* theme_name);
int launcher_get_theme(launcher_context_t* context, char* theme_name, size_t name_size);
int launcher_set_dark_mode(launcher_context_t* context, bool enabled);
bool launcher_is_dark_mode(launcher_context_t* context);

// Gesture handling
int launcher_register_gesture_handler(launcher_context_t* context, gesture_callback_t callback, void* user_data);
int launcher_unregister_gesture_handler(launcher_context_t* context);
int launcher_enable_gesture(launcher_context_t* context, launcher_gesture_t gesture, bool enabled);

// Event handling
int launcher_register_event_callback(launcher_context_t* context, launcher_event_callback_t callback, void* user_data);
int launcher_unregister_event_callback(launcher_context_t* context);

// Settings and preferences
int launcher_save_settings(launcher_context_t* context);
int launcher_load_settings(launcher_context_t* context);
int launcher_reset_to_defaults(launcher_context_t* context);

// Accessibility
int launcher_enable_accessibility(launcher_context_t* context, bool enabled);
bool launcher_is_accessibility_enabled(launcher_context_t* context);
int launcher_announce_app_focus(launcher_context_t* context, const char* package_name);

// Statistics and usage
int launcher_get_app_usage_stats(launcher_context_t* context, const char* package_name, uint32_t* usage_count, uint64_t* last_used);
int launcher_get_most_used_apps(launcher_context_t* context, app_info_t* apps, size_t* app_count, size_t max_count);

#ifdef __cplusplus
}
#endif

#endif // OAOS_LAUNCHER_H