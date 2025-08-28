#ifndef OAOS_HOME_SCREEN_H
#define OAOS_HOME_SCREEN_H

#include "oaos/launcher.h"
#include "oaos/ui_framework.h"
#include <memory>
#include <vector>
#include <string>

namespace oaos {
namespace launcher {

class HomeScreen {
public:
    HomeScreen(ui_context_t* ui_context, const launcher_config_t* config);
    ~HomeScreen();

    int initialize();
    void cleanup();
    
    void show();
    void hide();
    bool isVisible() const { return visible_; }
    
    // Wallpaper management
    int setWallpaper(const char* wallpaper_path);
    std::string getWallpaper() const { return wallpaper_path_; }
    
    // Theme management
    void applyTheme(const char* theme_name, bool dark_mode);
    
    // Grid management
    void setGridSize(uint32_t columns, uint32_t rows);
    void getGridSize(uint32_t* columns, uint32_t* rows) const;
    
    // App shortcuts
    int addAppShortcut(const char* package_name, uint32_t x, uint32_t y);
    int removeAppShortcut(const char* package_name);
    int moveAppShortcut(const char* package_name, uint32_t x, uint32_t y);
    
    // Widget management
    int addWidget(const char* widget_id, uint32_t x, uint32_t y);
    int removeWidget(const char* widget_id);
    int moveWidget(const char* widget_id, uint32_t x, uint32_t y);
    
    // Event handling
    void handleTouchEvent(float x, float y, bool pressed);
    void handleGestureEvent(launcher_gesture_t gesture, float x, float y);
    
    // Rendering
    void render();

private:
    struct AppShortcut {
        std::string package_name;
        std::string display_name;
        std::string icon_path;
        uint32_t grid_x, grid_y;
        ui_widget_t* widget;
    };
    
    struct HomeWidget {
        std::string widget_id;
        uint32_t grid_x, grid_y;
        uint32_t grid_width, grid_height;
        ui_widget_t* widget;
    };

    ui_context_t* ui_context_;
    const launcher_config_t* config_;
    bool initialized_ = false;
    bool visible_ = false;
    
    // UI components
    ui_widget_t* root_container_;
    ui_widget_t* wallpaper_widget_;
    ui_widget_t* grid_container_;
    ui_widget_t* dock_container_;
    ui_widget_t* status_bar_;
    
    // Content
    std::vector<AppShortcut> app_shortcuts_;
    std::vector<HomeWidget> widgets_;
    std::string wallpaper_path_;
    std::string current_theme_;
    bool dark_mode_ = false;
    
    // Grid properties
    uint32_t grid_columns_;
    uint32_t grid_rows_;
    uint32_t cell_width_;
    uint32_t cell_height_;
    
    // Helper methods
    int createUIComponents();
    void destroyUIComponents();
    void layoutComponents();
    void updateWallpaper();
    void updateGridLayout();
    void createAppShortcutWidget(AppShortcut& shortcut);
    void createWidgetContainer(HomeWidget& widget);
    bool isGridPositionFree(uint32_t x, uint32_t y, uint32_t width = 1, uint32_t height = 1);
    void calculateCellDimensions();
    ui_rect_t getGridCellBounds(uint32_t x, uint32_t y, uint32_t width = 1, uint32_t height = 1);
    
    // Event callbacks
    static void onAppShortcutClicked(const ui_event_t* event, void* user_data);
    static void onLongPress(const ui_event_t* event, void* user_data);
};

} // namespace launcher
} // namespace oaos

#endif // OAOS_HOME_SCREEN_H