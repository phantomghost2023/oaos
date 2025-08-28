#include "ui_context.h"
#include "widget_base.h"
#include "../graphics/graphics_context.h"
#include "../theming/theme_manager.h"
#include "../core/ui_framework_core.cpp"
#include <algorithm>

namespace oaos {
namespace ui {

UIContext::UIContext(uint32_t width, uint32_t height)
    : width_(width), height_(height) {
    // Register this context with the framework
    oaos::ui::UIFramework::getInstance().registerContext(reinterpret_cast<ui_context_t*>(this));
}

UIContext::~UIContext() {
    // Unregister this context from the framework
    oaos::ui::UIFramework::getInstance().unregisterContext(reinterpret_cast<ui_context_t*>(this));
}

void UIContext::resize(uint32_t width, uint32_t height) {
    if (width_ != width || height_ != height) {
        width_ = width;
        height_ = height;
        layoutWidgets();
    }
}

void UIContext::addWidget(std::shared_ptr<Widget> widget) {
    if (widget && std::find(widgets_.begin(), widgets_.end(), widget) == widgets_.end()) {
        widgets_.push_back(widget);
        layoutWidgets();
    }
}

void UIContext::removeWidget(std::shared_ptr<Widget> widget) {
    auto it = std::find(widgets_.begin(), widgets_.end(), widget);
    if (it != widgets_.end()) {
        if (focused_widget_ == widget) {
            focused_widget_.reset();
        }
        widgets_.erase(it);
        layoutWidgets();
    }
}

void UIContext::setTheme(std::shared_ptr<Theme> theme) {
    theme_ = theme;
}

void UIContext::render() {
    auto& framework = oaos::ui::UIFramework::getInstance();
    if (!framework.isInitialized()) {
        return;
    }
    
    Renderer* renderer = framework.getGraphicsContext()->getRenderer();
    if (!renderer) {
        return;
    }
    
    renderer->beginFrame();
    
    // Clear background
    ui_color_t bg_color = theme_ ? theme_->getBackgroundColor() : ui_color_t{1.0f, 1.0f, 1.0f, 1.0f};
    renderer->clear(bg_color);
    
    // Render all widgets
    for (auto& widget : widgets_) {
        if (widget) {
            widget->render(renderer);
        }
    }
    
    renderer->endFrame();
}

void UIContext::handleEvent(const ui_event_t& event) {
    // Find target widget for the event
    std::shared_ptr<Widget> target_widget;
    
    if (event.type == UI_EVENT_CLICK || event.type == UI_EVENT_TOUCH) {
        // For click/touch events, find widget at coordinates
        // This is simplified - real implementation would extract coordinates from event data
        target_widget = findWidgetAt(0, 0); // Placeholder coordinates
    } else if (focused_widget_) {
        // For other events, use focused widget
        target_widget = focused_widget_;
    }
    
    if (target_widget) {
        target_widget->handleEvent(event);
    }
}

void UIContext::setFocusedWidget(std::shared_ptr<Widget> widget) {
    if (focused_widget_ != widget) {
        focused_widget_ = widget;
        
        // Notify accessibility manager
        auto& framework = oaos::ui::UIFramework::getInstance();
        if (framework.getAccessibilityManager()) {
            framework.getAccessibilityManager()->setFocusedWidget(widget.get());
        }
    }
}

std::shared_ptr<Widget> UIContext::findWidgetAt(int32_t x, int32_t y) {
    // Search from top to bottom (reverse order for proper z-order)
    for (auto it = widgets_.rbegin(); it != widgets_.rend(); ++it) {
        auto& widget = *it;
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

void UIContext::layoutWidgets() {
    // Basic layout - just ensure widgets fit within context bounds
    for (auto& widget : widgets_) {
        if (widget) {
            widget->layout();
        }
    }
}

} // namespace ui
} // namespace oaos

// C API implementations
extern "C" {

ui_context_t* ui_context_create(uint32_t width, uint32_t height) {
    try {
        auto context = new oaos::ui::UIContext(width, height);
        return reinterpret_cast<ui_context_t*>(context);
    } catch (const std::exception& e) {
        return nullptr;
    }
}

void ui_context_destroy(ui_context_t* context) {
    if (context) {
        delete reinterpret_cast<oaos::ui::UIContext*>(context);
    }
}

void ui_context_render(ui_context_t* context) {
    if (context) {
        reinterpret_cast<oaos::ui::UIContext*>(context)->render();
    }
}

}