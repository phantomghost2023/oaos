#include "app_drawer.h"
#include <iostream>

namespace oaos {
namespace launcher {

AppDrawer::AppDrawer(ui_context_t* ui_context, const launcher_config_t* config)
    : ui_context_(ui_context), config_(config) {
}

AppDrawer::~AppDrawer() {
    cleanup();
}

int AppDrawer::initialize() {
    if (initialized_) {
        return 0;
    }

    try {
        if (createUIComponents() != 0) {
            std::cerr << "Failed to create app drawer UI components" << std::endl;
            return -1;
        }
        
        refreshApps();
        initialized_ = true;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "App drawer initialization failed: " << e.what() << std::endl;
        return -1;
    }
}

void AppDrawer::cleanup() {
    if (!initialized_) {
        return;
    }
    
    destroyUIComponents();
    initialized_ = false;
}

void AppDrawer::show() {
    if (!initialized_) {
        return;
    }
    
    if (drawer_container_) {
        ui_widget_set_visible(drawer_container_, true);
    }
    
    visible_ = true;
}

void AppDrawer::hide() {
    if (!initialized_) {
        return;
    }
    
    if (drawer_container_) {
        ui_widget_set_visible(drawer_container_, false);
    }
    
    visible_ = false;
}

void AppDrawer::refreshApps() {
    if (!initialized_) {
        return;
    }
    
    updateAppGrid();
    updateCategoryTabs();
}

void AppDrawer::searchApps(const char* query) {
    if (!query) {
        return;
    }
    
    current_search_ = query;
    updateAppGrid();
}

void AppDrawer::clearSearch() {
    current_search_.clear();
    updateAppGrid();
}

void AppDrawer::showCategory(const char* category) {
    if (!category) {
        return;
    }
    
    current_category_ = category;
    updateAppGrid();
}

void AppDrawer::showAllApps() {
    current_category_.clear();
    updateAppGrid();
}

void AppDrawer::applyTheme(const char* theme_name, bool dark_mode) {
    if (!theme_name || !initialized_) {
        return;
    }
    
    // Apply theme to app drawer components
    ui_theme_t* theme = ui_theme_create(dark_mode ? UI_THEME_DARK : UI_THEME_LIGHT);
    if (theme) {
        if (drawer_container_) {
            ui_color_t bg_color = ui_theme_get_color(theme, "background");
            ui_widget_set_background_color(drawer_container_, bg_color);
        }
        
        if (search_bar_) {
            ui_color_t surface_color = ui_theme_get_color(theme, "surface");
            ui_widget_set_background_color(search_bar_, surface_color);
        }
        
        ui_theme_destroy(theme);
    }
}

int AppDrawer::createUIComponents() {
    try {
        // Create main drawer container
        drawer_container_ = ui_widget_create(UI_WIDGET_CONTAINER);
        if (!drawer_container_) {
            return -1;
        }
        
        ui_rect_t drawer_bounds = {0, 0, 1920, 1080};
        ui_widget_set_bounds(drawer_container_, &drawer_bounds);
        ui_layout_linear(drawer_container_, true); // Vertical layout
        ui_widget_set_visible(drawer_container_, false); // Hidden by default
        
        // Create search bar
        search_bar_ = ui_text_field_create("Search apps...");
        if (search_bar_) {
            ui_rect_t search_bounds = {50, 50, 1820, 60};
            ui_widget_set_bounds(search_bar_, &search_bounds);
            ui_widget_set_accessibility_label(search_bar_, "App search");
            ui_widget_set_accessibility_hint(search_bar_, "Type to search for applications");
            ui_widget_set_event_callback(search_bar_, onSearchChanged, this);
            ui_widget_add_child(drawer_container_, search_bar_);
        }
        
        // Create category tabs
        category_tabs_ = ui_widget_create(UI_WIDGET_CONTAINER);
        if (category_tabs_) {
            ui_rect_t tabs_bounds = {0, 120, 1920, 80};
            ui_widget_set_bounds(category_tabs_, &tabs_bounds);
            ui_layout_linear(category_tabs_, false); // Horizontal layout
            ui_widget_add_child(drawer_container_, category_tabs_);
        }
        
        // Create app grid
        app_grid_ = ui_widget_create(UI_WIDGET_CONTAINER);
        if (app_grid_) {
            ui_rect_t grid_bounds = {0, 200, 1920, 880};
            ui_widget_set_bounds(app_grid_, &grid_bounds);
            ui_layout_grid(app_grid_, 6, 0); // 6 columns, auto rows
            ui_widget_add_child(drawer_container_, app_grid_);
        }
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Failed to create app drawer UI components: " << e.what() << std::endl;
        return -1;
    }
}

void AppDrawer::destroyUIComponents() {
    if (app_grid_) {
        ui_widget_destroy(app_grid_);
        app_grid_ = nullptr;
    }
    
    if (category_tabs_) {
        ui_widget_destroy(category_tabs_);
        category_tabs_ = nullptr;
    }
    
    if (search_bar_) {
        ui_widget_destroy(search_bar_);
        search_bar_ = nullptr;
    }
    
    if (drawer_container_) {
        ui_widget_destroy(drawer_container_);
        drawer_container_ = nullptr;
    }
}

void AppDrawer::updateAppGrid() {
    if (!app_grid_) {
        return;
    }
    
    // Clear existing apps
    // In a real implementation, this would populate the grid with actual apps
    std::cout << "Updating app grid with search: '" << current_search_ 
              << "' category: '" << current_category_ << "'" << std::endl;
}

void AppDrawer::updateCategoryTabs() {
    if (!category_tabs_) {
        return;
    }
    
    // Update category tabs
    // In a real implementation, this would create category buttons
    std::cout << "Updating category tabs" << std::endl;
}

void AppDrawer::onAppClicked(const ui_event_t* event, void* user_data) {
    if (!event || !user_data) {
        return;
    }
    
    AppDrawer* drawer = static_cast<AppDrawer*>(user_data);
    std::cout << "App clicked in drawer" << std::endl;
    
    // Hide drawer after app selection
    drawer->hide();
}

void AppDrawer::onSearchChanged(const ui_event_t* event, void* user_data) {
    if (!event || !user_data) {
        return;
    }
    
    AppDrawer* drawer = static_cast<AppDrawer*>(user_data);
    // In a real implementation, this would get the search text from the event
    drawer->searchApps(""); // Placeholder
}

void AppDrawer::handleSearchInput(const char* text) {
    searchApps(text);
}

void AppDrawer::handleAppSelection(const char* package_name) {
    std::cout << "App selected: " << (package_name ? package_name : "unknown") << std::endl;
    hide();
}

} // namespace launcher
} // namespace oaos