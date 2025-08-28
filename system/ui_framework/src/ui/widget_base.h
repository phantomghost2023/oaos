#ifndef OAOS_WIDGET_BASE_H
#define OAOS_WIDGET_BASE_H

#include "oaos/ui_framework.h"
#include <vector>
#include <memory>
#include <string>

namespace oaos {
namespace ui {

class Widget {
public:
    Widget(ui_widget_type_t type);
    virtual ~Widget();

    // Basic properties
    ui_widget_type_t getType() const { return type_; }
    void setBounds(const ui_rect_t& bounds);
    ui_rect_t getBounds() const { return bounds_; }
    void setVisible(bool visible);
    bool isVisible() const { return visible_; }
    void setEnabled(bool enabled);
    bool isEnabled() const { return enabled_; }

    // Hierarchy management
    void addChild(std::shared_ptr<Widget> child);
    void removeChild(std::shared_ptr<Widget> child);
    const std::vector<std::shared_ptr<Widget>>& getChildren() const { return children_; }
    Widget* getParent() const { return parent_; }

    // Event handling
    void setEventCallback(ui_event_callback_t callback, void* user_data);
    virtual void handleEvent(const ui_event_t& event);

    // Accessibility
    void setAccessibilityLabel(const std::string& label);
    void setAccessibilityHint(const std::string& hint);
    const std::string& getAccessibilityLabel() const { return accessibility_label_; }
    const std::string& getAccessibilityHint() const { return accessibility_hint_; }

    // Rendering
    virtual void render(class Renderer* renderer);
    virtual void layout();

    // Style properties
    void setBackgroundColor(ui_color_t color);
    ui_color_t getBackgroundColor() const { return background_color_; }
    void setBorderRadius(float radius);
    float getBorderRadius() const { return border_radius_; }
    void setElevation(float elevation);
    float getElevation() const { return elevation_; }

protected:
    virtual void onBoundsChanged() {}
    virtual void onVisibilityChanged() {}
    virtual void onEnabledChanged() {}
    virtual void onRender(class Renderer* renderer) {}

private:
    ui_widget_type_t type_;
    ui_rect_t bounds_;
    bool visible_;
    bool enabled_;
    Widget* parent_;
    std::vector<std::shared_ptr<Widget>> children_;
    
    ui_event_callback_t event_callback_;
    void* event_user_data_;
    
    std::string accessibility_label_;
    std::string accessibility_hint_;
    
    ui_color_t background_color_;
    float border_radius_;
    float elevation_;
};

} // namespace ui
} // namespace oaos

#endif // OAOS_WIDGET_BASE_H