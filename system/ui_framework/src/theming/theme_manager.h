#ifndef OAOS_THEME_MANAGER_H
#define OAOS_THEME_MANAGER_H

#include "oaos/ui_framework.h"
#include <string>
#include <unordered_map>
#include <memory>
#include <functional>

namespace oaos {
namespace ui {

class Theme;

class ThemeManager {
public:
    ThemeManager();
    ~ThemeManager();

    int initialize();
    void cleanup();

    // Theme management
    std::shared_ptr<Theme> createTheme(ui_theme_type_t type);
    void setActiveTheme(std::shared_ptr<Theme> theme);
    std::shared_ptr<Theme> getActiveTheme() const;
    
    // Built-in themes
    std::shared_ptr<Theme> getLightTheme();
    std::shared_ptr<Theme> getDarkTheme();
    std::shared_ptr<Theme> getAutoTheme();
    
    // Theme switching
    void switchToLightTheme();
    void switchToDarkTheme();
    void switchToAutoTheme();
    
    // System theme detection
    bool isSystemDarkMode() const;
    void setSystemThemeCallback(std::function<void(bool)> callback);
    
    // Color utilities
    ui_color_t getThemeColor(const std::string& color_name) const;
    void setThemeColor(const std::string& color_name, ui_color_t color);
    
    // Theme change notifications
    using ThemeChangeCallback = std::function<void(std::shared_ptr<Theme>)>;
    void addThemeChangeListener(ThemeChangeCallback callback);
    void removeThemeChangeListener(ThemeChangeCallback callback);

private:
    struct ThemeManagerData;
    std::unique_ptr<ThemeManagerData> data_;
    
    void initializeBuiltinThemes();
    void notifyThemeChanged();
    void updateAutoTheme();
};

class Theme {
public:
    Theme(ui_theme_type_t type);
    ~Theme() = default;

    ui_theme_type_t getType() const { return type_; }
    
    // Color management
    void setColor(const std::string& name, ui_color_t color);
    ui_color_t getColor(const std::string& name) const;
    bool hasColor(const std::string& name) const;
    
    // Predefined color getters
    ui_color_t getPrimaryColor() const;
    ui_color_t getOnPrimaryColor() const;
    ui_color_t getSecondaryColor() const;
    ui_color_t getOnSecondaryColor() const;
    ui_color_t getSurfaceColor() const;
    ui_color_t getOnSurfaceColor() const;
    ui_color_t getBackgroundColor() const;
    ui_color_t getOnBackgroundColor() const;
    ui_color_t getErrorColor() const;
    ui_color_t getOnErrorColor() const;
    ui_color_t getOutlineColor() const;
    ui_color_t getSurfaceVariantColor() const;
    ui_color_t getOnSurfaceVariantColor() const;
    
    // Typography
    void setFontSize(const std::string& style, float size);
    float getFontSize(const std::string& style) const;
    
    // Dimensions
    void setDimension(const std::string& name, float value);
    float getDimension(const std::string& name) const;
    
    // Animation durations
    void setAnimationDuration(const std::string& name, uint32_t duration_ms);
    uint32_t getAnimationDuration(const std::string& name) const;

private:
    ui_theme_type_t type_;
    std::unordered_map<std::string, ui_color_t> colors_;
    std::unordered_map<std::string, float> font_sizes_;
    std::unordered_map<std::string, float> dimensions_;
    std::unordered_map<std::string, uint32_t> animation_durations_;
    
    void initializeDefaultColors();
    void initializeDefaultTypography();
    void initializeDefaultDimensions();
    void initializeDefaultAnimations();
};

} // namespace ui
} // namespace oaos

#endif // OAOS_THEME_MANAGER_H