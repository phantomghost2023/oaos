#ifndef OAOS_ACCESSIBILITY_MANAGER_H
#define OAOS_ACCESSIBILITY_MANAGER_H

#include "oaos/ui_framework.h"
#include <string>
#include <memory>
#include <vector>
#include <functional>

namespace oaos {
namespace ui {

class Widget;
class ScreenReader;

class AccessibilityManager {
public:
    AccessibilityManager();
    ~AccessibilityManager();

    int initialize();
    void cleanup();

    // Screen reader functionality
    bool isScreenReaderEnabled() const;
    void enableScreenReader(bool enable);
    void announce(const std::string& text);
    void announceWithPriority(const std::string& text, int priority);

    // Focus management
    void setFocusedWidget(Widget* widget);
    Widget* getFocusedWidget() const;
    void moveFocusNext();
    void moveFocusPrevious();

    // Widget registration
    void registerWidget(Widget* widget);
    void unregisterWidget(Widget* widget);
    void updateWidgetAccessibility(Widget* widget);

    // Accessibility events
    void notifyWidgetChanged(Widget* widget);
    void notifyWidgetFocused(Widget* widget);
    void notifyWidgetActivated(Widget* widget);

    // Accessibility settings
    void setFontScale(float scale);
    float getFontScale() const;
    void setHighContrast(bool enabled);
    bool isHighContrastEnabled() const;
    void setReduceMotion(bool enabled);
    bool isReduceMotionEnabled() const;

    // Touch exploration
    void enableTouchExploration(bool enable);
    bool isTouchExplorationEnabled() const;
    void handleTouchExploration(int32_t x, int32_t y);

private:
    struct AccessibilityData;
    std::unique_ptr<AccessibilityData> data_;

    void initializeScreenReader();
    void updateFocusOrder();
    Widget* findWidgetAt(int32_t x, int32_t y);
    std::string getWidgetDescription(Widget* widget);
};

} // namespace ui
} // namespace oaos

#endif // OAOS_ACCESSIBILITY_MANAGER_H