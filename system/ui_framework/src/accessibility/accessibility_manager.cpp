#include "accessibility_manager.h"
#include "screen_reader.h"
#include "../ui/widget_base.h"
#include <algorithm>
#include <iostream>

namespace oaos {
namespace ui {

struct AccessibilityManager::AccessibilityData {
    std::unique_ptr<ScreenReader> screen_reader;
    std::vector<Widget*> registered_widgets;
    std::vector<Widget*> focus_order;
    Widget* focused_widget = nullptr;
    int current_focus_index = -1;
    
    // Settings
    bool screen_reader_enabled = false;
    bool touch_exploration_enabled = false;
    bool high_contrast_enabled = false;
    bool reduce_motion_enabled = false;
    float font_scale = 1.0f;
};

AccessibilityManager::AccessibilityManager()
    : data_(std::make_unique<AccessibilityData>()) {
}

AccessibilityManager::~AccessibilityManager() {
    cleanup();
}

int AccessibilityManager::initialize() {
    try {
        initializeScreenReader();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize accessibility manager: " << e.what() << std::endl;
        return -1;
    }
}

void AccessibilityManager::cleanup() {
    if (data_->screen_reader) {
        data_->screen_reader->cleanup();
        data_->screen_reader.reset();
    }
    
    data_->registered_widgets.clear();
    data_->focus_order.clear();
    data_->focused_widget = nullptr;
    data_->current_focus_index = -1;
}

bool AccessibilityManager::isScreenReaderEnabled() const {
    return data_->screen_reader_enabled;
}

void AccessibilityManager::enableScreenReader(bool enable) {
    if (data_->screen_reader_enabled != enable) {
        data_->screen_reader_enabled = enable;
        
        if (enable && data_->screen_reader) {
            data_->screen_reader->start();
            announce("Screen reader enabled");
        } else if (data_->screen_reader) {
            data_->screen_reader->stop();
        }
    }
}

void AccessibilityManager::announce(const std::string& text) {
    announceWithPriority(text, 0);
}

void AccessibilityManager::announceWithPriority(const std::string& text, int priority) {
    if (data_->screen_reader_enabled && data_->screen_reader) {
        data_->screen_reader->speak(text, priority);
    }
}

void AccessibilityManager::setFocusedWidget(Widget* widget) {
    if (data_->focused_widget != widget) {
        Widget* previous_focus = data_->focused_widget;
        data_->focused_widget = widget;
        
        // Update focus index
        auto it = std::find(data_->focus_order.begin(), data_->focus_order.end(), widget);
        if (it != data_->focus_order.end()) {
            data_->current_focus_index = std::distance(data_->focus_order.begin(), it);
        } else {
            data_->current_focus_index = -1;
        }
        
        // Notify about focus change
        if (widget) {
            notifyWidgetFocused(widget);
        }
    }
}

Widget* AccessibilityManager::getFocusedWidget() const {
    return data_->focused_widget;
}

void AccessibilityManager::moveFocusNext() {
    if (data_->focus_order.empty()) {
        return;
    }
    
    int next_index = (data_->current_focus_index + 1) % data_->focus_order.size();
    Widget* next_widget = data_->focus_order[next_index];
    
    if (next_widget && next_widget->isVisible() && next_widget->isEnabled()) {
        setFocusedWidget(next_widget);
    }
}

void AccessibilityManager::moveFocusPrevious() {
    if (data_->focus_order.empty()) {
        return;
    }
    
    int prev_index = data_->current_focus_index - 1;
    if (prev_index < 0) {
        prev_index = data_->focus_order.size() - 1;
    }
    
    Widget* prev_widget = data_->focus_order[prev_index];
    if (prev_widget && prev_widget->isVisible() && prev_widget->isEnabled()) {
        setFocusedWidget(prev_widget);
    }
}

void AccessibilityManager::registerWidget(Widget* widget) {
    if (widget && std::find(data_->registered_widgets.begin(), 
                           data_->registered_widgets.end(), widget) == data_->registered_widgets.end()) {
        data_->registered_widgets.push_back(widget);
        updateFocusOrder();
    }
}

void AccessibilityManager::unregisterWidget(Widget* widget) {
    auto it = std::find(data_->registered_widgets.begin(), data_->registered_widgets.end(), widget);
    if (it != data_->registered_widgets.end()) {
        data_->registered_widgets.erase(it);
        
        // Remove from focus order
        auto focus_it = std::find(data_->focus_order.begin(), data_->focus_order.end(), widget);
        if (focus_it != data_->focus_order.end()) {
            data_->focus_order.erase(focus_it);
        }
        
        // Clear focus if this widget was focused
        if (data_->focused_widget == widget) {
            data_->focused_widget = nullptr;
            data_->current_focus_index = -1;
        }
        
        updateFocusOrder();
    }
}

void AccessibilityManager::updateWidgetAccessibility(Widget* widget) {
    if (widget && data_->screen_reader_enabled) {
        // Update accessibility information for the widget
        // This could trigger announcements if the widget content changed
    }
}

void AccessibilityManager::notifyWidgetChanged(Widget* widget) {
    if (widget && data_->screen_reader_enabled) {
        std::string description = getWidgetDescription(widget);
        if (!description.empty()) {
            announceWithPriority(description + " changed", 1);
        }
    }
}

void AccessibilityManager::notifyWidgetFocused(Widget* widget) {
    if (widget && data_->screen_reader_enabled) {
        std::string description = getWidgetDescription(widget);
        if (!description.empty()) {
            announceWithPriority(description, 2);
        }
    }
}

void AccessibilityManager::notifyWidgetActivated(Widget* widget) {
    if (widget && data_->screen_reader_enabled) {
        std::string description = getWidgetDescription(widget);
        if (!description.empty()) {
            announceWithPriority(description + " activated", 2);
        }
    }
}

void AccessibilityManager::setFontScale(float scale) {
    data_->font_scale = std::max(0.5f, std::min(3.0f, scale));
}

float AccessibilityManager::getFontScale() const {
    return data_->font_scale;
}

void AccessibilityManager::setHighContrast(bool enabled) {
    data_->high_contrast_enabled = enabled;
}

bool AccessibilityManager::isHighContrastEnabled() const {
    return data_->high_contrast_enabled;
}

void AccessibilityManager::setReduceMotion(bool enabled) {
    data_->reduce_motion_enabled = enabled;
}

bool AccessibilityManager::isReduceMotionEnabled() const {
    return data_->reduce_motion_enabled;
}

void AccessibilityManager::enableTouchExploration(bool enable) {
    data_->touch_exploration_enabled = enable;
    if (enable && data_->screen_reader_enabled) {
        announce("Touch exploration enabled");
    }
}

bool AccessibilityManager::isTouchExplorationEnabled() const {
    return data_->touch_exploration_enabled;
}

void AccessibilityManager::handleTouchExploration(int32_t x, int32_t y) {
    if (!data_->touch_exploration_enabled || !data_->screen_reader_enabled) {
        return;
    }
    
    Widget* widget = findWidgetAt(x, y);
    if (widget && widget != data_->focused_widget) {
        setFocusedWidget(widget);
    }
}

void AccessibilityManager::initializeScreenReader() {
    data_->screen_reader = std::make_unique<ScreenReader>();
    if (data_->screen_reader->initialize() != 0) {
        throw std::runtime_error("Failed to initialize screen reader");
    }
}

void AccessibilityManager::updateFocusOrder() {
    data_->focus_order.clear();
    
    // Build focus order based on widget hierarchy and position
    // This is a simplified implementation - real implementation would
    // consider tab order, spatial relationships, etc.
    for (Widget* widget : data_->registered_widgets) {
        if (widget && widget->isVisible() && widget->isEnabled()) {
            // Only add focusable widgets (buttons, inputs, etc.)
            ui_widget_type_t type = widget->getType();
            if (type == UI_WIDGET_BUTTON || type == UI_WIDGET_INPUT || 
                type == UI_WIDGET_LIST) {
                data_->focus_order.push_back(widget);
            }
        }
    }
    
    // Sort by position (top-to-bottom, left-to-right)
    std::sort(data_->focus_order.begin(), data_->focus_order.end(),
        [](Widget* a, Widget* b) {
            ui_rect_t bounds_a = a->getBounds();
            ui_rect_t bounds_b = b->getBounds();
            
            if (bounds_a.y != bounds_b.y) {
                return bounds_a.y < bounds_b.y;
            }
            return bounds_a.x < bounds_b.x;
        });
}

Widget* AccessibilityManager::findWidgetAt(int32_t x, int32_t y) {
    // Find the topmost widget at the given coordinates
    for (auto it = data_->registered_widgets.rbegin(); it != data_->registered_widgets.rend(); ++it) {
        Widget* widget = *it;
        if (widget && widget->isVisible()) {
            ui_rect_t bounds = widget->getBounds();
            if (x >= bounds.x && x < bounds.x + static_cast<int32_t>(bounds.width) &&
                y >= bounds.y && y < bounds.y + static_cast<int32_t>(bounds.height)) {
                return widget;
            }
        }
    }
    return nullptr;
}

std::string AccessibilityManager::getWidgetDescription(Widget* widget) {
    if (!widget) {
        return "";
    }
    
    std::string description = widget->getAccessibilityLabel();
    if (description.empty()) {
        // Generate default description based on widget type
        switch (widget->getType()) {
            case UI_WIDGET_BUTTON:
                description = "Button";
                break;
            case UI_WIDGET_TEXT:
                description = "Text";
                break;
            case UI_WIDGET_INPUT:
                description = "Text field";
                break;
            case UI_WIDGET_LIST:
                description = "List";
                break;
            case UI_WIDGET_CONTAINER:
                description = "Container";
                break;
            case UI_WIDGET_CARD:
                description = "Card";
                break;
            default:
                description = "Element";
                break;
        }
    }
    
    // Add hint if available
    const std::string& hint = widget->getAccessibilityHint();
    if (!hint.empty()) {
        description += ". " + hint;
    }
    
    return description;
}

} // namespace ui
} // namespace oaos