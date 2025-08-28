#include "widget_base.h"
#include "../graphics/renderer.h"
#include <algorithm>

namespace oaos {
namespace ui {

Widget::Widget(ui_widget_type_t type)
    : type_(type)
    , bounds_{0, 0, 0, 0}
    , visible_(true)
    , enabled_(true)
    , parent_(nullptr)
    , event_callback_(nullptr)
    , event_user_data_(nullptr)
    , background_color_{1.0f, 1.0f, 1.0f, 1.0f}
    , border_radius_(0.0f)
    , elevation_(0.0f) {
}

Widget::~Widget() = default;

void Widget::setBounds(const ui_rect_t& bounds) {
    if (bounds_.x != bounds.x || bounds_.y != bounds.y ||
        bounds_.width != bounds.width || bounds_.height != bounds.height) {
        bounds_ = bounds;
        onBoundsChanged();
        layout();
    }
}

void Widget::setVisible(bool visible) {
    if (visible_ != visible) {
        visible_ = visible;
        onVisibilityChanged();
    }
}

void Widget::setEnabled(bool enabled) {
    if (enabled_ != enabled) {
        enabled_ = enabled;
        onEnabledChanged();
    }
}

void Widget::addChild(std::shared_ptr<Widget> child) {
    if (child && child->parent_ != this) {
        if (child->parent_) {
            child->parent_->removeChild(child);
        }
        child->parent_ = this;
        children_.push_back(child);
        layout();
    }
}

void Widget::removeChild(std::shared_ptr<Widget> child) {
    auto it = std::find(children_.begin(), children_.end(), child);
    if (it != children_.end()) {
        (*it)->parent_ = nullptr;
        children_.erase(it);
        layout();
    }
}

void Widget::setEventCallback(ui_event_callback_t callback, void* user_data) {
    event_callback_ = callback;
    event_user_data_ = user_data;
}

void Widget::handleEvent(const ui_event_t& event) {
    if (event_callback_) {
        event_callback_(&event, event_user_data_);
    }
}

void Widget::setAccessibilityLabel(const std::string& label) {
    accessibility_label_ = label;
}

void Widget::setAccessibilityHint(const std::string& hint) {
    accessibility_hint_ = hint;
}

void Widget::render(Renderer* renderer) {
    if (!visible_) {
        return;
    }

    // Draw background
    if (background_color_.a > 0.0f) {
        renderer->drawRect(bounds_, background_color_);
    }

    // Call derived class rendering
    onRender(renderer);

    // Render children
    for (auto& child : children_) {
        child->render(renderer);
    }
}

void Widget::layout() {
    // Default layout does nothing
    // Derived classes can override this
}

void Widget::setBackgroundColor(ui_color_t color) {
    background_color_ = color;
}

void Widget::setBorderRadius(float radius) {
    border_radius_ = radius;
}

void Widget::setElevation(float elevation) {
    elevation_ = elevation;
}

} // namespace ui
} // namespace oaos