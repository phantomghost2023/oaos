#ifndef OAOS_UI_FRAMEWORK_H
#define OAOS_UI_FRAMEWORK_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
typedef struct ui_context ui_context_t;
typedef struct ui_widget ui_widget_t;
typedef struct ui_theme ui_theme_t;

// Graphics backend types
typedef enum {
    UI_GRAPHICS_VULKAN,
    UI_GRAPHICS_OPENGL_ES
} ui_graphics_backend_t;

// Color structure
typedef struct {
    float r, g, b, a;
} ui_color_t;

// Rectangle structure
typedef struct {
    int32_t x, y;
    uint32_t width, height;
} ui_rect_t;

// Theme types
typedef enum {
    UI_THEME_LIGHT,
    UI_THEME_DARK,
    UI_THEME_AUTO
} ui_theme_type_t;

// Widget types
typedef enum {
    UI_WIDGET_BUTTON,
    UI_WIDGET_TEXT,
    UI_WIDGET_INPUT,
    UI_WIDGET_CONTAINER,
    UI_WIDGET_LIST,
    UI_WIDGET_CARD
} ui_widget_type_t;

// Event types
typedef enum {
    UI_EVENT_CLICK,
    UI_EVENT_TOUCH,
    UI_EVENT_KEY,
    UI_EVENT_FOCUS,
    UI_EVENT_ACCESSIBILITY
} ui_event_type_t;

// Event structure
typedef struct {
    ui_event_type_t type;
    ui_widget_t* target;
    void* data;
    uint32_t timestamp;
} ui_event_t;

// Event callback
typedef void (*ui_event_callback_t)(const ui_event_t* event, void* user_data);

// Core UI Framework API
int ui_framework_init(ui_graphics_backend_t backend);
void ui_framework_cleanup(void);
ui_context_t* ui_context_create(uint32_t width, uint32_t height);
void ui_context_destroy(ui_context_t* context);
void ui_context_render(ui_context_t* context);

// Widget API
ui_widget_t* ui_widget_create(ui_widget_type_t type);
void ui_widget_destroy(ui_widget_t* widget);
void ui_widget_set_bounds(ui_widget_t* widget, const ui_rect_t* bounds);
void ui_widget_set_visible(ui_widget_t* widget, bool visible);
void ui_widget_set_enabled(ui_widget_t* widget, bool enabled);
void ui_widget_add_child(ui_widget_t* parent, ui_widget_t* child);
void ui_widget_set_event_callback(ui_widget_t* widget, ui_event_callback_t callback, void* user_data);

// Material Design Components
ui_widget_t* ui_button_create(const char* text);
ui_widget_t* ui_card_create(void);
ui_widget_t* ui_text_field_create(const char* hint);
void ui_button_set_style(ui_widget_t* button, const char* style);
void ui_card_set_elevation(ui_widget_t* card, float elevation);

// Theme API
ui_theme_t* ui_theme_create(ui_theme_type_t type);
void ui_theme_destroy(ui_theme_t* theme);
void ui_theme_apply(ui_context_t* context, ui_theme_t* theme);
ui_color_t ui_theme_get_color(ui_theme_t* theme, const char* color_name);
void ui_theme_set_color(ui_theme_t* theme, const char* color_name, ui_color_t color);

// Accessibility API
int ui_accessibility_init(void);
void ui_accessibility_cleanup(void);
void ui_accessibility_announce(const char* text);
void ui_widget_set_accessibility_label(ui_widget_t* widget, const char* label);
void ui_widget_set_accessibility_hint(ui_widget_t* widget, const char* hint);
bool ui_accessibility_is_screen_reader_enabled(void);

// Layout API
void ui_layout_linear(ui_widget_t* container, bool vertical);
void ui_layout_grid(ui_widget_t* container, uint32_t columns, uint32_t rows);
void ui_layout_flex(ui_widget_t* container);

#ifdef __cplusplus
}
#endif

#endif // OAOS_UI_FRAMEWORK_H