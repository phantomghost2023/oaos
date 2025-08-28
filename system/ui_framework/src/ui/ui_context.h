#ifndef OAOS_UI_CONTEXT_H
#define OAOS_UI_CONTEXT_H

#include "oaos/ui_framework.h"
#include <memory>
#include <vector>

namespace oaos {
namespace ui {

class Widget;
class Renderer;
class Theme;

class UIContext {
public:
    UIContext(uint32_t width, uint32_t height);
    ~UIContext();

    uint32_t getWidth() const { return width_; }
    uint32_t getHeight() const { return height_; }
    void resize(uint32_t width, uint32_t height);

    void addWidget(std::shared_ptr<Widget> widget);
    void removeWidget(std::shared_ptr<Widget> widget);
    const std::vector<std::shared_ptr<Widget>>& getWidgets() const { return widgets_; }

    void setTheme(std::shared_ptr<Theme> theme);
    std::shared_ptr<Theme> getTheme() const { return theme_; }

    void render();
    void handleEvent(const ui_event_t& event);

    // Focus management
    void setFocusedWidget(std::shared_ptr<Widget> widget);
    std::shared_ptr<Widget> getFocusedWidget() const { return focused_widget_; }

    // Hit testing
    std::shared_ptr<Widget> findWidgetAt(int32_t x, int32_t y);

private:
    uint32_t width_;
    uint32_t height_;
    std::vector<std::shared_ptr<Widget>> widgets_;
    std::shared_ptr<Widget> focused_widget_;
    std::shared_ptr<Theme> theme_;
    
    void layoutWidgets();
};

} // namespace ui
} // namespace oaos

#endif // OAOS_UI_CONTEXT_H