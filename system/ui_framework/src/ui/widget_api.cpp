#include "oaos/ui_framework.h"
#include "widget_base.h"
#include "material_components.h"
#include "../theming/theme_manager.h"
#include "../accessibility/accessibility_manager.h"
#include "../core/ui_framework_core.cpp"
#include <unordered_map>
#include <memory>

// Widget handle management
static std::unordered_map<ui_widget_t*, std::shared_ptr<oaos::ui::Widget>> widget_handles;
static std::unordered_map<ui_theme_t*, std::shared_ptr<oaos::ui::Theme>> theme_handles;

// Helper functions
static std::shared_ptr<oaos::ui::Widget> get_widget(ui_widget_t* handle) {
    auto it = widget_handles.find(handle);
    return (it != widget_handles.end()) ? it->second : nullptr;
}

static std::shared_ptr<oaos::ui::Theme> get_theme(ui_theme_t* handle) {
    auto it = theme_handles.find(handle);
    return (it != theme_handles.end()) ? it->second : nullptr;
}

extern "C" {

// Widget API
ui_widget_t* ui_widget_create(ui_widget_type_t type) {
    try {
        std::shared_ptr<oaos::ui::Widget> widget;
        
        switch (type) {
            case UI_WIDGET_BUTTON:
                widget = std::make_shared<oaos::ui::MaterialButton>();
                break;
            case UI_WIDGET_TEXT:
                widget = std::make_shared<oaos::ui::Widget>(type);
                break;
            case UI_WIDGET_INPUT:
                widget = std::make_shared<oaos::ui::MaterialTextField>();
                break;
            case UI_WIDGET_CONTAINER:
                widget = std::make_shared<oaos::ui::MaterialContainer>();
                break;
            case UI_WIDGET_LIST:
                widget = std::make_shared<oaos::ui::MaterialList>();
                break;
            case UI_WIDGET_CARD:
                widget = std::make_shared<oaos::ui::MaterialCard>();
                break;
            default:
                return nullptr;
        }
        
        ui_widget_t* handle = reinterpret_cast<ui_widget_t*>(widget.get());
        widget_handles[handle] = widget;
        
        // Register with accessibility manager
        auto& framework = oaos::ui::UIFramework::getInstance();
        if (framework.getAccessibilityManager()) {
            framework.getAccessibilityManager()->registerWidget(widget.get());
        }
        
        return handle;
    } catch (const std::exception& e) {
        return nullptr;
    }
}

void ui_widget_destroy(ui_widget_t* widget) {
    if (widget) {
        auto shared_widget = get_widget(widget);
        if (shared_widget) {
            // Unregister from accessibility manager
            auto& framework = oaos::ui::UIFramework::getInstance();
            if (framework.getAccessibilityManager()) {
                framework.getAccessibilityManager()->unregisterWidget(shared_widget.get());
            }
        }
        widget_handles.erase(widget);
    }
}

void ui_widget_set_bounds(ui_widget_t* widget, const ui_rect_t* bounds) {
    auto shared_widget = get_widget(widget);
    if (shared_widget && bounds) {
        shared_widget->setBounds(*bounds);
    }
}

void ui_widget_set_visible(ui_widget_t* widget, bool visible) {
    auto shared_widget = get_widget(widget);
    if (shared_widget) {
        shared_widget->setVisible(visible);
    }
}

void ui_widget_set_enabled(ui_widget_t* widget, bool enabled) {
    auto shared_widget = get_widget(widget);
    if (shared_widget) {
        shared_widget->setEnabled(enabled);
    }
}

void ui_widget_add_child(ui_widget_t* parent, ui_widget_t* child) {
    auto shared_parent = get_widget(parent);
    auto shared_child = get_widget(child);
    if (shared_parent && shared_child) {
        shared_parent->addChild(shared_child);
    }
}

void ui_widget_set_event_callback(ui_widget_t* widget, ui_event_callback_t callback, void* user_data) {
    auto shared_widget = get_widget(widget);
    if (shared_widget) {
        shared_widget->setEventCallback(callback, user_data);
    }
}

// Material Design Components
ui_widget_t* ui_button_create(const char* text) {
    try {
        std::string button_text = text ? text : "";
        auto button = std::make_shared<oaos::ui::MaterialButton>(button_text);
        
        ui_widget_t* handle = reinterpret_cast<ui_widget_t*>(button.get());
        widget_handles[handle] = button;
        
        // Register with accessibility manager
        auto& framework = oaos::ui::UIFramework::getInstance();
        if (framework.getAccessibilityManager()) {
            framework.getAccessibilityManager()->registerWidget(button.get());
        }
        
        return handle;
    } catch (const std::exception& e) {
        return nullptr;
    }
}

ui_widget_t* ui_card_create(void) {
    try {
        auto card = std::make_shared<oaos::ui::MaterialCard>();
        
        ui_widget_t* handle = reinterpret_cast<ui_widget_t*>(card.get());
        widget_handles[handle] = card;
        
        return handle;
    } catch (const std::exception& e) {
        return nullptr;
    }
}

ui_widget_t* ui_text_field_create(const char* hint) {
    try {
        std::string hint_text = hint ? hint : "";
        auto text_field = std::make_shared<oaos::ui::MaterialTextField>(hint_text);
        
        ui_widget_t* handle = reinterpret_cast<ui_widget_t*>(text_field.get());
        widget_handles[handle] = text_field;
        
        // Register with accessibility manager
        auto& framework = oaos::ui::UIFramework::getInstance();
        if (framework.getAccessibilityManager()) {
            framework.getAccessibilityManager()->registerWidget(text_field.get());
        }
        
        return handle;
    } catch (const std::exception& e) {
        return nullptr;
    }
}

void ui_button_set_style(ui_widget_t* button, const char* style) {
    auto shared_widget = get_widget(button);
    if (shared_widget) {
        auto material_button = std::dynamic_pointer_cast<oaos::ui::MaterialButton>(shared_widget);
        if (material_button && style) {
            // Map string to style enum
            if (strcmp(style, "filled") == 0) {
                material_button->setStyle(oaos::ui::MaterialButton::Style::FILLED);
            } else if (strcmp(style, "outlined") == 0) {
                material_button->setStyle(oaos::ui::MaterialButton::Style::OUTLINED);
            } else if (strcmp(style, "text") == 0) {
                material_button->setStyle(oaos::ui::MaterialButton::Style::TEXT);
            } else if (strcmp(style, "elevated") == 0) {
                material_button->setStyle(oaos::ui::MaterialButton::Style::ELEVATED);
            } else if (strcmp(style, "tonal") == 0) {
                material_button->setStyle(oaos::ui::MaterialButton::Style::TONAL);
            }
        }
    }
}

void ui_card_set_elevation(ui_widget_t* card, float elevation) {
    auto shared_widget = get_widget(card);
    if (shared_widget) {
        auto material_card = std::dynamic_pointer_cast<oaos::ui::MaterialCard>(shared_widget);
        if (material_card) {
            material_card->setElevation(elevation);
        }
    }
}

// Theme API
ui_theme_t* ui_theme_create(ui_theme_type_t type) {
    try {
        auto& framework = oaos::ui::UIFramework::getInstance();
        if (!framework.getThemeManager()) {
            return nullptr;
        }
        
        auto theme = framework.getThemeManager()->createTheme(type);
        ui_theme_t* handle = reinterpret_cast<ui_theme_t*>(theme.get());
        theme_handles[handle] = theme;
        
        return handle;
    } catch (const std::exception& e) {
        return nullptr;
    }
}

void ui_theme_destroy(ui_theme_t* theme) {
    if (theme) {
        theme_handles.erase(theme);
    }
}

void ui_theme_apply(ui_context_t* context, ui_theme_t* theme) {
    auto ui_context = reinterpret_cast<oaos::ui::UIContext*>(context);
    auto shared_theme = get_theme(theme);
    if (ui_context && shared_theme) {
        ui_context->setTheme(shared_theme);
    }
}

ui_color_t ui_theme_get_color(ui_theme_t* theme, const char* color_name) {
    auto shared_theme = get_theme(theme);
    if (shared_theme && color_name) {
        return shared_theme->getColor(color_name);
    }
    return {1.0f, 1.0f, 1.0f, 1.0f}; // Default white
}

void ui_theme_set_color(ui_theme_t* theme, const char* color_name, ui_color_t color) {
    auto shared_theme = get_theme(theme);
    if (shared_theme && color_name) {
        shared_theme->setColor(color_name, color);
    }
}

// Accessibility API
int ui_accessibility_init(void) {
    auto& framework = oaos::ui::UIFramework::getInstance();
    return framework.getAccessibilityManager() ? 0 : -1;
}

void ui_accessibility_cleanup(void) {
    // Handled by framework cleanup
}

void ui_accessibility_announce(const char* text) {
    auto& framework = oaos::ui::UIFramework::getInstance();
    if (framework.getAccessibilityManager() && text) {
        framework.getAccessibilityManager()->announce(text);
    }
}

void ui_widget_set_accessibility_label(ui_widget_t* widget, const char* label) {
    auto shared_widget = get_widget(widget);
    if (shared_widget && label) {
        shared_widget->setAccessibilityLabel(label);
    }
}

void ui_widget_set_accessibility_hint(ui_widget_t* widget, const char* hint) {
    auto shared_widget = get_widget(widget);
    if (shared_widget && hint) {
        shared_widget->setAccessibilityHint(hint);
    }
}

bool ui_accessibility_is_screen_reader_enabled(void) {
    auto& framework = oaos::ui::UIFramework::getInstance();
    if (framework.getAccessibilityManager()) {
        return framework.getAccessibilityManager()->isScreenReaderEnabled();
    }
    return false;
}

// Layout API
void ui_layout_linear(ui_widget_t* container, bool vertical) {
    auto shared_widget = get_widget(container);
    if (shared_widget) {
        auto material_container = std::dynamic_pointer_cast<oaos::ui::MaterialContainer>(shared_widget);
        if (material_container) {
            auto layout_type = vertical ? 
                oaos::ui::MaterialContainer::LayoutType::LINEAR_VERTICAL :
                oaos::ui::MaterialContainer::LayoutType::LINEAR_HORIZONTAL;
            material_container->setLayoutType(layout_type);
        }
    }
}

void ui_layout_grid(ui_widget_t* container, uint32_t columns, uint32_t rows) {
    auto shared_widget = get_widget(container);
    if (shared_widget) {
        auto material_container = std::dynamic_pointer_cast<oaos::ui::MaterialContainer>(shared_widget);
        if (material_container) {
            material_container->setLayoutType(oaos::ui::MaterialContainer::LayoutType::GRID);
            material_container->setGridColumns(columns);
            // Note: MaterialContainer doesn't have setGridRows, but we could extend it
        }
    }
}

void ui_layout_flex(ui_widget_t* container) {
    auto shared_widget = get_widget(container);
    if (shared_widget) {
        auto material_container = std::dynamic_pointer_cast<oaos::ui::MaterialContainer>(shared_widget);
        if (material_container) {
            material_container->setLayoutType(oaos::ui::MaterialContainer::LayoutType::FLEX);
        }
    }
}

}