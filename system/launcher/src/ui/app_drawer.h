#ifndef OAOS_APP_DRAWER_H
#define OAOS_APP_DRAWER_H

#include "oaos/launcher.h"
#include "oaos/ui_framework.h"
#include <memory>
#include <vector>
#include <string>

namespace oaos {
namespace launcher {

class AppDrawer {
public:
    AppDrawer(ui_context_t* ui_context, const launcher_config_t* config);
    ~AppDrawer();

    int initialize();
    void cleanup();
    
    void show();
    void hide();
    bool isVisible() const { return visible_; }
    
    // App management
    void refreshApps();
    void searchApps(const char* query);
    void clearSearch();
    
    // Categories
    void showCategory(const char* category);
    void showAllApps();
    
    // Theme management
    void applyTheme(const char* theme_name, bool dark_mode);
    
    // Event handling
    void handleSearchInput(const char* text);
    void handleAppSelection(const char* package_name);

private:
    ui_context_t* ui_context_;
    const launcher_config_t* config_;
    bool initialized_ = false;
    bool visible_ = false;
    
    // UI components
    ui_widget_t* drawer_container_;
    ui_widget_t* search_bar_;
    ui_widget_t* category_tabs_;
    ui_widget_t* app_grid_;
    ui_widget_t* alphabetical_list_;
    
    // State
    std::string current_search_;
    std::string current_category_;
    bool show_categories_ = true;
    
    int createUIComponents();
    void destroyUIComponents();
    void updateAppGrid();
    void updateCategoryTabs();
    
    static void onAppClicked(const ui_event_t* event, void* user_data);
    static void onSearchChanged(const ui_event_t* event, void* user_data);
};

} // namespace launcher
} // namespace oaos

#endif // OAOS_APP_DRAWER_H