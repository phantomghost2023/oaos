#include "theme_manager.h"
#include <iostream>
#include <algorithm>

namespace oaos {
namespace ui {

struct ThemeManager::ThemeManagerData {
    std::shared_ptr<Theme> active_theme;
    std::shared_ptr<Theme> light_theme;
    std::shared_ptr<Theme> dark_theme;
    std::shared_ptr<Theme> auto_theme;
    
    std::vector<ThemeChangeCallback> theme_change_listeners;
    std::function<void(bool)> system_theme_callback;
    
    bool system_dark_mode = false;
};

ThemeManager::ThemeManager()
    : data_(std::make_unique<ThemeManagerData>()) {
}

ThemeManager::~ThemeManager() {
    cleanup();
}

int ThemeManager::initialize() {
    try {
        initializeBuiltinThemes();
        
        // Set light theme as default
        setActiveTheme(data_->light_theme);
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize theme manager: " << e.what() << std::endl;
        return -1;
    }
}

void ThemeManager::cleanup() {
    data_->theme_change_listeners.clear();
    data_->active_theme.reset();
    data_->light_theme.reset();
    data_->dark_theme.reset();
    data_->auto_theme.reset();
}

std::shared_ptr<Theme> ThemeManager::createTheme(ui_theme_type_t type) {
    return std::make_shared<Theme>(type);
}

void ThemeManager::setActiveTheme(std::shared_ptr<Theme> theme) {
    if (theme && data_->active_theme != theme) {
        data_->active_theme = theme;
        notifyThemeChanged();
    }
}

std::shared_ptr<Theme> ThemeManager::getActiveTheme() const {
    return data_->active_theme;
}

std::shared_ptr<Theme> ThemeManager::getLightTheme() {
    return data_->light_theme;
}

std::shared_ptr<Theme> ThemeManager::getDarkTheme() {
    return data_->dark_theme;
}

std::shared_ptr<Theme> ThemeManager::getAutoTheme() {
    return data_->auto_theme;
}

void ThemeManager::switchToLightTheme() {
    setActiveTheme(data_->light_theme);
}

void ThemeManager::switchToDarkTheme() {
    setActiveTheme(data_->dark_theme);
}

void ThemeManager::switchToAutoTheme() {
    setActiveTheme(data_->auto_theme);
    updateAutoTheme();
}

bool ThemeManager::isSystemDarkMode() const {
    return data_->system_dark_mode;
}

void ThemeManager::setSystemThemeCallback(std::function<void(bool)> callback) {
    data_->system_theme_callback = callback;
}

ui_color_t ThemeManager::getThemeColor(const std::string& color_name) const {
    if (data_->active_theme) {
        return data_->active_theme->getColor(color_name);
    }
    return {1.0f, 1.0f, 1.0f, 1.0f}; // Default white
}

void ThemeManager::setThemeColor(const std::string& color_name, ui_color_t color) {
    if (data_->active_theme) {
        data_->active_theme->setColor(color_name, color);
        notifyThemeChanged();
    }
}

void ThemeManager::addThemeChangeListener(ThemeChangeCallback callback) {
    data_->theme_change_listeners.push_back(callback);
}

void ThemeManager::removeThemeChangeListener(ThemeChangeCallback callback) {
    // Note: This is a simplified implementation
    // Real implementation would need to handle function comparison properly
}

void ThemeManager::initializeBuiltinThemes() {
    data_->light_theme = std::make_shared<Theme>(UI_THEME_LIGHT);
    data_->dark_theme = std::make_shared<Theme>(UI_THEME_DARK);
    data_->auto_theme = std::make_shared<Theme>(UI_THEME_AUTO);
}

void ThemeManager::notifyThemeChanged() {
    for (auto& callback : data_->theme_change_listeners) {
        callback(data_->active_theme);
    }
}

void ThemeManager::updateAutoTheme() {
    if (data_->auto_theme && data_->active_theme == data_->auto_theme) {
        // Copy colors from appropriate theme based on system setting
        std::shared_ptr<Theme> source_theme = data_->system_dark_mode ? 
            data_->dark_theme : data_->light_theme;
        
        // This is a simplified implementation
        // Real implementation would copy all theme properties
        notifyThemeChanged();
    }
}

// Theme Implementation
Theme::Theme(ui_theme_type_t type) : type_(type) {
    initializeDefaultColors();
    initializeDefaultTypography();
    initializeDefaultDimensions();
    initializeDefaultAnimations();
}

void Theme::setColor(const std::string& name, ui_color_t color) {
    colors_[name] = color;
}

ui_color_t Theme::getColor(const std::string& name) const {
    auto it = colors_.find(name);
    if (it != colors_.end()) {
        return it->second;
    }
    return {1.0f, 1.0f, 1.0f, 1.0f}; // Default white
}

bool Theme::hasColor(const std::string& name) const {
    return colors_.find(name) != colors_.end();
}

ui_color_t Theme::getPrimaryColor() const {
    return getColor("primary");
}

ui_color_t Theme::getOnPrimaryColor() const {
    return getColor("on_primary");
}

ui_color_t Theme::getSecondaryColor() const {
    return getColor("secondary");
}

ui_color_t Theme::getOnSecondaryColor() const {
    return getColor("on_secondary");
}

ui_color_t Theme::getSurfaceColor() const {
    return getColor("surface");
}

ui_color_t Theme::getOnSurfaceColor() const {
    return getColor("on_surface");
}

ui_color_t Theme::getBackgroundColor() const {
    return getColor("background");
}

ui_color_t Theme::getOnBackgroundColor() const {
    return getColor("on_background");
}

ui_color_t Theme::getErrorColor() const {
    return getColor("error");
}

ui_color_t Theme::getOnErrorColor() const {
    return getColor("on_error");
}

ui_color_t Theme::getOutlineColor() const {
    return getColor("outline");
}

ui_color_t Theme::getSurfaceVariantColor() const {
    return getColor("surface_variant");
}

ui_color_t Theme::getOnSurfaceVariantColor() const {
    return getColor("on_surface_variant");
}

void Theme::setFontSize(const std::string& style, float size) {
    font_sizes_[style] = size;
}

float Theme::getFontSize(const std::string& style) const {
    auto it = font_sizes_.find(style);
    if (it != font_sizes_.end()) {
        return it->second;
    }
    return 14.0f; // Default font size
}

void Theme::setDimension(const std::string& name, float value) {
    dimensions_[name] = value;
}

float Theme::getDimension(const std::string& name) const {
    auto it = dimensions_.find(name);
    if (it != dimensions_.end()) {
        return it->second;
    }
    return 0.0f;
}

void Theme::setAnimationDuration(const std::string& name, uint32_t duration_ms) {
    animation_durations_[name] = duration_ms;
}

uint32_t Theme::getAnimationDuration(const std::string& name) const {
    auto it = animation_durations_.find(name);
    if (it != animation_durations_.end()) {
        return it->second;
    }
    return 200; // Default 200ms
}

void Theme::initializeDefaultColors() {
    if (type_ == UI_THEME_LIGHT) {
        // Material 3 Light Theme Colors
        setColor("primary", {0.4f, 0.2f, 0.8f, 1.0f});
        setColor("on_primary", {1.0f, 1.0f, 1.0f, 1.0f});
        setColor("secondary", {0.38f, 0.35f, 0.8f, 1.0f});
        setColor("on_secondary", {1.0f, 1.0f, 1.0f, 1.0f});
        setColor("surface", {0.98f, 0.98f, 0.98f, 1.0f});
        setColor("on_surface", {0.1f, 0.1f, 0.1f, 1.0f});
        setColor("background", {1.0f, 1.0f, 1.0f, 1.0f});
        setColor("on_background", {0.1f, 0.1f, 0.1f, 1.0f});
        setColor("error", {0.73f, 0.2f, 0.2f, 1.0f});
        setColor("on_error", {1.0f, 1.0f, 1.0f, 1.0f});
        setColor("outline", {0.5f, 0.5f, 0.5f, 1.0f});
        setColor("surface_variant", {0.9f, 0.9f, 0.9f, 1.0f});
        setColor("on_surface_variant", {0.3f, 0.3f, 0.3f, 1.0f});
    } else if (type_ == UI_THEME_DARK) {
        // Material 3 Dark Theme Colors
        setColor("primary", {0.7f, 0.5f, 1.0f, 1.0f});
        setColor("on_primary", {0.1f, 0.0f, 0.3f, 1.0f});
        setColor("secondary", {0.7f, 0.65f, 1.0f, 1.0f});
        setColor("on_secondary", {0.1f, 0.05f, 0.3f, 1.0f});
        setColor("surface", {0.1f, 0.1f, 0.1f, 1.0f});
        setColor("on_surface", {0.9f, 0.9f, 0.9f, 1.0f});
        setColor("background", {0.05f, 0.05f, 0.05f, 1.0f});
        setColor("on_background", {0.9f, 0.9f, 0.9f, 1.0f});
        setColor("error", {1.0f, 0.5f, 0.5f, 1.0f});
        setColor("on_error", {0.3f, 0.0f, 0.0f, 1.0f});
        setColor("outline", {0.6f, 0.6f, 0.6f, 1.0f});
        setColor("surface_variant", {0.2f, 0.2f, 0.2f, 1.0f});
        setColor("on_surface_variant", {0.8f, 0.8f, 0.8f, 1.0f});
    } else {
        // Auto theme starts with light colors
        initializeDefaultColors();
    }
}

void Theme::initializeDefaultTypography() {
    // Material 3 Typography Scale
    setFontSize("display_large", 57.0f);
    setFontSize("display_medium", 45.0f);
    setFontSize("display_small", 36.0f);
    setFontSize("headline_large", 32.0f);
    setFontSize("headline_medium", 28.0f);
    setFontSize("headline_small", 24.0f);
    setFontSize("title_large", 22.0f);
    setFontSize("title_medium", 16.0f);
    setFontSize("title_small", 14.0f);
    setFontSize("body_large", 16.0f);
    setFontSize("body_medium", 14.0f);
    setFontSize("body_small", 12.0f);
    setFontSize("label_large", 14.0f);
    setFontSize("label_medium", 12.0f);
    setFontSize("label_small", 11.0f);
}

void Theme::initializeDefaultDimensions() {
    // Material 3 Spacing and Dimensions
    setDimension("spacing_xs", 4.0f);
    setDimension("spacing_sm", 8.0f);
    setDimension("spacing_md", 16.0f);
    setDimension("spacing_lg", 24.0f);
    setDimension("spacing_xl", 32.0f);
    
    setDimension("border_radius_xs", 4.0f);
    setDimension("border_radius_sm", 8.0f);
    setDimension("border_radius_md", 12.0f);
    setDimension("border_radius_lg", 16.0f);
    setDimension("border_radius_xl", 28.0f);
    
    setDimension("elevation_1", 1.0f);
    setDimension("elevation_2", 3.0f);
    setDimension("elevation_3", 6.0f);
    setDimension("elevation_4", 8.0f);
    setDimension("elevation_5", 12.0f);
}

void Theme::initializeDefaultAnimations() {
    // Material 3 Motion Durations
    setAnimationDuration("short1", 50);
    setAnimationDuration("short2", 100);
    setAnimationDuration("short3", 150);
    setAnimationDuration("short4", 200);
    setAnimationDuration("medium1", 250);
    setAnimationDuration("medium2", 300);
    setAnimationDuration("medium3", 350);
    setAnimationDuration("medium4", 400);
    setAnimationDuration("long1", 450);
    setAnimationDuration("long2", 500);
    setAnimationDuration("long3", 550);
    setAnimationDuration("long4", 600);
}

} // namespace ui
} // namespace oaos