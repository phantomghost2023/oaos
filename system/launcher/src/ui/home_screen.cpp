#include "home_screen.h"
#include <iostream>
#include <algorithm>
#include <cstring>

namespace oaos {
namespace launcher {

HomeScreen::HomeScreen(ui_context_t* ui_context, const launcher_config_t* config)
    : ui_context_(ui_context), config_(config) {
    
    grid_columns_ = config_->grid_columns;
    grid_rows_ = config_->grid_rows;
    wallpaper_path_ = config_->wallpaper_path;
    current_theme_ = config_->theme_name;
    dark_mode_ = config_->dark_mode;
}

HomeScreen::~HomeScreen() {
    cleanup();
}

int HomeScreen::initialize() {
    if (initialized_) {
        return 0;
    }

    try {
        // Calculate cell dimensions
        calculateCellDimensions();
        
        // Create UI components
        if (createUIComponents() != 0) {
            std::cerr << "Failed to create home screen UI components" << std::endl;
            return -1;
        }
        
        // Set up initial layout
        layoutComponents();
        
        // Apply current theme
        applyTheme(current_theme_.c_str(), dark_mode_);
        
        // Set wallpaper
        updateWallpaper();
        
        initialized_ = true;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Home screen initialization failed: " << e.what() << std::endl;
        return -1;
    }
}

void HomeScreen::cleanup() {
    if (!initialized_) {
        return;
    }
    
    destroyUIComponents();
    app_shortcuts_.clear();
    widgets_.clear();
    
    initialized_ = false;
}

void HomeScreen::show() {
    if (!initialized_) {
        return;
    }
    
    if (root_container_) {
        ui_widget_set_visible(root_container_, true);
    }
    
    visible_ = true;
}

void HomeScreen::hide() {
    if (!initialized_) {
        return;
    }
    
    if (root_container_) {
        ui_widget_set_visible(root_container_, false);
    }
    
    visible_ = false;
}

int HomeScreen::setWallpaper(const char* wallpaper_path) {
    if (!wallpaper_path) {
        return -1;
    }
    
    wallpaper_path_ = wallpaper_path;
    
    if (initialized_) {
        updateWallpaper();
    }
    
    return 0;
}

void HomeScreen::applyTheme(const char* theme_name, bool dark_mode) {
    if (!theme_name) {
        return;
    }
    
    current_theme_ = theme_name;
    dark_mode_ = dark_mode;
    
    if (!initialized_) {
        return;
    }
    
    // Create and apply theme
    ui_theme_t* theme = ui_theme_create(dark_mode ? UI_THEME_DARK : UI_THEME_LIGHT);
    if (theme) {
        ui_theme_apply(ui_context_, theme);
        
        // Update component colors based on theme
        if (status_bar_) {
            ui_color_t bg_color = ui_theme_get_color(theme, "surface");
            ui_widget_set_background_color(status_bar_, bg_color);
        }
        
        if (dock_container_) {
            ui_color_t dock_color = ui_theme_get_color(theme, "surface_variant");
            dock_color.a = 0.9f; // Semi-transparent
            ui_widget_set_background_color(dock_container_, dock_color);
        }
        
        ui_theme_destroy(theme);
    }
}

void HomeScreen::setGridSize(uint32_t columns, uint32_t rows) {
    grid_columns_ = columns;
    grid_rows_ = rows;
    
    if (initialized_) {
        calculateCellDimensions();
        updateGridLayout();
    }
}

void HomeScreen::getGridSize(uint32_t* columns, uint32_t* rows) const {
    if (columns) *columns = grid_columns_;
    if (rows) *rows = grid_rows_;
}

int HomeScreen::addAppShortcut(const char* package_name, uint32_t x, uint32_t y) {
    if (!package_name || !initialized_) {
        return -1;
    }
    
    // Check if position is free
    if (!isGridPositionFree(x, y)) {
        return -1;
    }
    
    // Check if app shortcut already exists
    auto it = std::find_if(app_shortcuts_.begin(), app_shortcuts_.end(),
        [package_name](const AppShortcut& shortcut) {
            return shortcut.package_name == package_name;
        });
    
    if (it != app_shortcuts_.end()) {
        // Move existing shortcut
        return moveAppShortcut(package_name, x, y);
    }
    
    // Create new shortcut
    AppShortcut shortcut;
    shortcut.package_name = package_name;
    shortcut.display_name = package_name; // Would be loaded from app info
    shortcut.icon_path = "/usr/share/icons/default-app.png"; // Default icon
    shortcut.grid_x = x;
    shortcut.grid_y = y;
    shortcut.widget = nullptr;
    
    // Create widget for shortcut
    createAppShortcutWidget(shortcut);
    
    app_shortcuts_.push_back(shortcut);
    return 0;
}

int HomeScreen::removeAppShortcut(const char* package_name) {
    if (!package_name) {
        return -1;
    }
    
    auto it = std::find_if(app_shortcuts_.begin(), app_shortcuts_.end(),
        [package_name](const AppShortcut& shortcut) {
            return shortcut.package_name == package_name;
        });
    
    if (it != app_shortcuts_.end()) {
        if (it->widget) {
            ui_widget_destroy(it->widget);
        }
        app_shortcuts_.erase(it);
        return 0;
    }
    
    return -1;
}

int HomeScreen::moveAppShortcut(const char* package_name, uint32_t x, uint32_t y) {
    if (!package_name) {
        return -1;
    }
    
    auto it = std::find_if(app_shortcuts_.begin(), app_shortcuts_.end(),
        [package_name](const AppShortcut& shortcut) {
            return shortcut.package_name == package_name;
        });
    
    if (it != app_shortcuts_.end()) {
        // Check if new position is free (excluding current position)
        if (x != it->grid_x || y != it->grid_y) {
            if (!isGridPositionFree(x, y)) {
                return -1;
            }
        }
        
        it->grid_x = x;
        it->grid_y = y;
        
        // Update widget position
        if (it->widget) {
            ui_rect_t bounds = getGridCellBounds(x, y);
            ui_widget_set_bounds(it->widget, &bounds);
        }
        
        return 0;
    }
    
    return -1;
}

void HomeScreen::handleTouchEvent(float x, float y, bool pressed) {
    if (!initialized_ || !visible_) {
        return;
    }
    
    // Handle touch events on home screen
    // This would be integrated with the gesture system
    (void)x; (void)y; (void)pressed;
}

void HomeScreen::handleGestureEvent(launcher_gesture_t gesture, float x, float y) {
    if (!initialized_ || !visible_) {
        return;
    }
    
    switch (gesture) {
        case GESTURE_SWIPE_UP:
            // Show app drawer
            std::cout << "Swipe up gesture - showing app drawer" << std::endl;
            break;
        case GESTURE_SWIPE_DOWN:
            // Show notification panel
            std::cout << "Swipe down gesture - showing notifications" << std::endl;
            break;
        case GESTURE_PINCH_OUT:
            // Show widget picker or overview
            std::cout << "Pinch out gesture - showing overview" << std::endl;
            break;
        default:
            break;
    }
    
    (void)x; (void)y;
}

void HomeScreen::render() {
    if (!initialized_ || !visible_) {
        return;
    }
    
    // Rendering is handled by the UI framework
    // This method could be used for custom rendering if needed
}

int HomeScreen::createUIComponents() {
    try {
        // Create root container
        root_container_ = ui_widget_create(UI_WIDGET_CONTAINER);
        if (!root_container_) {
            return -1;
        }
        
        ui_rect_t screen_bounds = {0, 0, 1920, 1080}; // Default screen size
        ui_widget_set_bounds(root_container_, &screen_bounds);
        ui_layout_linear(root_container_, true); // Vertical layout
        
        // Create status bar
        status_bar_ = ui_widget_create(UI_WIDGET_CONTAINER);
        if (status_bar_) {
            ui_rect_t status_bounds = {0, 0, 1920, 60};
            ui_widget_set_bounds(status_bar_, &status_bounds);
            ui_widget_add_child(root_container_, status_bar_);
        }
        
        // Create wallpaper widget
        wallpaper_widget_ = ui_widget_create(UI_WIDGET_CONTAINER);
        if (wallpaper_widget_) {
            ui_rect_t wallpaper_bounds = {0, 60, 1920, 960};
            ui_widget_set_bounds(wallpaper_widget_, &wallpaper_bounds);
            ui_widget_add_child(root_container_, wallpaper_widget_);
        }
        
        // Create grid container
        grid_container_ = ui_widget_create(UI_WIDGET_CONTAINER);
        if (grid_container_) {
            ui_rect_t grid_bounds = {0, 60, 1920, 960};
            ui_widget_set_bounds(grid_container_, &grid_bounds);
            ui_widget_add_child(root_container_, grid_container_);
        }
        
        // Create dock container
        dock_container_ = ui_widget_create(UI_WIDGET_CONTAINER);
        if (dock_container_) {
            ui_rect_t dock_bounds = {0, 1020, 1920, 60};
            ui_widget_set_bounds(dock_container_, &dock_bounds);
            ui_layout_linear(dock_container_, false); // Horizontal layout
            ui_widget_add_child(root_container_, dock_container_);
        }
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Failed to create UI components: " << e.what() << std::endl;
        return -1;
    }
}

void HomeScreen::destroyUIComponents() {
    // Destroy app shortcut widgets
    for (auto& shortcut : app_shortcuts_) {
        if (shortcut.widget) {
            ui_widget_destroy(shortcut.widget);
        }
    }
    
    // Destroy home widgets
    for (auto& widget : widgets_) {
        if (widget.widget) {
            ui_widget_destroy(widget.widget);
        }
    }
    
    // Destroy main UI components
    if (dock_container_) {
        ui_widget_destroy(dock_container_);
        dock_container_ = nullptr;
    }
    
    if (grid_container_) {
        ui_widget_destroy(grid_container_);
        grid_container_ = nullptr;
    }
    
    if (wallpaper_widget_) {
        ui_widget_destroy(wallpaper_widget_);
        wallpaper_widget_ = nullptr;
    }
    
    if (status_bar_) {
        ui_widget_destroy(status_bar_);
        status_bar_ = nullptr;
    }
    
    if (root_container_) {
        ui_widget_destroy(root_container_);
        root_container_ = nullptr;
    }
}

void HomeScreen::layoutComponents() {
    if (!initialized_) {
        return;
    }
    
    // Layout is handled by the UI framework's layout managers
    // This method could be used for custom layout logic if needed
}

void HomeScreen::updateWallpaper() {
    if (!wallpaper_widget_) {
        return;
    }
    
    // Set wallpaper background
    // In a real implementation, this would load and set the wallpaper image
    ui_color_t wallpaper_color = {0.2f, 0.4f, 0.8f, 1.0f}; // Default blue
    ui_widget_set_background_color(wallpaper_widget_, wallpaper_color);
}

void HomeScreen::updateGridLayout() {
    // Update positions of all app shortcuts and widgets based on new grid size
    for (auto& shortcut : app_shortcuts_) {
        if (shortcut.widget) {
            ui_rect_t bounds = getGridCellBounds(shortcut.grid_x, shortcut.grid_y);
            ui_widget_set_bounds(shortcut.widget, &bounds);
        }
    }
    
    for (auto& widget : widgets_) {
        if (widget.widget) {
            ui_rect_t bounds = getGridCellBounds(widget.grid_x, widget.grid_y, 
                                               widget.grid_width, widget.grid_height);
            ui_widget_set_bounds(widget.widget, &bounds);
        }
    }
}

void HomeScreen::createAppShortcutWidget(AppShortcut& shortcut) {
    if (!grid_container_) {
        return;
    }
    
    // Create button widget for app shortcut
    shortcut.widget = ui_button_create(shortcut.display_name.c_str());
    if (shortcut.widget) {
        ui_rect_t bounds = getGridCellBounds(shortcut.grid_x, shortcut.grid_y);
        ui_widget_set_bounds(shortcut.widget, &bounds);
        
        // Set accessibility properties
        ui_widget_set_accessibility_label(shortcut.widget, shortcut.display_name.c_str());
        ui_widget_set_accessibility_hint(shortcut.widget, "Double tap to launch application");
        
        // Set event callback
        ui_widget_set_event_callback(shortcut.widget, onAppShortcutClicked, (void*)&shortcut);
        
        ui_widget_add_child(grid_container_, shortcut.widget);
    }
}

bool HomeScreen::isGridPositionFree(uint32_t x, uint32_t y, uint32_t width, uint32_t height) {
    // Check bounds
    if (x + width > grid_columns_ || y + height > grid_rows_) {
        return false;
    }
    
    // Check for overlaps with app shortcuts
    for (const auto& shortcut : app_shortcuts_) {
        if (shortcut.grid_x < x + width && shortcut.grid_x + 1 > x &&
            shortcut.grid_y < y + height && shortcut.grid_y + 1 > y) {
            return false;
        }
    }
    
    // Check for overlaps with widgets
    for (const auto& widget : widgets_) {
        if (widget.grid_x < x + width && widget.grid_x + widget.grid_width > x &&
            widget.grid_y < y + height && widget.grid_y + widget.grid_height > y) {
            return false;
        }
    }
    
    return true;
}

void HomeScreen::calculateCellDimensions() {
    // Calculate cell dimensions based on screen size and grid
    // Assuming screen size of 1920x960 for the grid area
    uint32_t grid_width = 1920;
    uint32_t grid_height = 960;
    
    cell_width_ = grid_width / grid_columns_;
    cell_height_ = grid_height / grid_rows_;
}

ui_rect_t HomeScreen::getGridCellBounds(uint32_t x, uint32_t y, uint32_t width, uint32_t height) {
    ui_rect_t bounds;
    bounds.x = x * cell_width_;
    bounds.y = 60 + y * cell_height_; // Offset by status bar height
    bounds.width = width * cell_width_;
    bounds.height = height * cell_height_;
    return bounds;
}

void HomeScreen::onAppShortcutClicked(const ui_event_t* event, void* user_data) {
    if (!event || !user_data) {
        return;
    }
    
    AppShortcut* shortcut = static_cast<AppShortcut*>(user_data);
    std::cout << "App shortcut clicked: " << shortcut->package_name << std::endl;
    
    // Launch the application
    // This would be handled by the launcher core
}

void HomeScreen::onLongPress(const ui_event_t* event, void* user_data) {
    if (!event || !user_data) {
        return;
    }
    
    std::cout << "Long press detected - entering edit mode" << std::endl;
    // Enter edit mode for rearranging icons and widgets
}

// Placeholder implementations for widget management
int HomeScreen::addWidget(const char* widget_id, uint32_t x, uint32_t y) {
    (void)widget_id; (void)x; (void)y;
    return 0;
}

int HomeScreen::removeWidget(const char* widget_id) {
    (void)widget_id;
    return 0;
}

int HomeScreen::moveWidget(const char* widget_id, uint32_t x, uint32_t y) {
    (void)widget_id; (void)x; (void)y;
    return 0;
}

} // namespace launcher
} // namespace oaos