#include "settings_main_screen.h"
#include "oaos/ui_framework.h"
#include "oaos/settings.h"
#include <iostream>

namespace oaos {
namespace settings {
namespace ui {

class SettingsMainScreen {
public:
    SettingsMainScreen(SettingsApp* app) : app_(app), window_(nullptr) {}

    bool initialize() {
        try {
            // Create main window
            window_ = oaos::ui::UIContext::getInstance().createWindow(
                "OAOS Settings", 800, 600
            );
            
            if (!window_) {
                std::cerr << "Failed to create settings window" << std::endl;
                return false;
            }

            setupUI();
            return true;

        } catch (const std::exception& e) {
            std::cerr << "Failed to initialize settings main screen: " << e.what() << std::endl;
            return false;
        }
    }

    void show() {
        if (window_) {
            window_->show();
        }
    }

    void hide() {
        if (window_) {
            window_->hide();
        }
    }

private:
    SettingsApp* app_;
    oaos::ui::Window* window_;
    std::vector<oaos::ui::Widget*> category_buttons_;

    void setupUI() {
        // Create main layout
        auto main_layout = window_->createVerticalLayout();
        
        // Create header
        createHeader(main_layout);
        
        // Create settings categories
        createCategoriesGrid(main_layout);
        
        // Create footer
        createFooter(main_layout);
    }

    void createHeader(oaos::ui::Layout* parent) {
        auto header_layout = parent->createHorizontalLayout();
        header_layout->setPadding(16);
        
        // Settings title
        auto title = header_layout->createLabel("Settings");
        title->setTextSize(24);
        title->setTextWeight(oaos::ui::TextWeight::BOLD);
        
        // Search button
        auto search_button = header_layout->createButton("Search");
        search_button->setIcon("search");
        search_button->onClick([this]() {
            showSearchDialog();
        });
    }

    void createCategoriesGrid(oaos::ui::Layout* parent) {
        auto scroll_view = parent->createScrollView();
        auto grid_layout = scroll_view->createGridLayout(2); // 2 columns
        grid_layout->setPadding(16);
        grid_layout->setSpacing(12);

        // Get all settings sections
        auto sections = app_->getSettingsManager()->getAllSections();
        
        for (const auto& section : sections) {
            createCategoryCard(grid_layout, section);
        }
    }

    void createCategoryCard(oaos::ui::Layout* parent, const SettingsSection& section) {
        auto card = parent->createCard();
        card->setPadding(16);
        card->setElevation(2);
        
        auto card_layout = card->createVerticalLayout();
        
        // Category icon and title
        auto header_layout = card_layout->createHorizontalLayout();
        
        auto icon = header_layout->createIcon(getCategoryIcon(section.category));
        icon->setSize(32, 32);
        
        auto title = header_layout->createLabel(section.title);
        title->setTextSize(18);
        title->setTextWeight(oaos::ui::TextWeight::MEDIUM);
        
        // Category description
        auto description = card_layout->createLabel(section.description);
        description->setTextSize(14);
        description->setTextColor(oaos::ui::Color::SECONDARY_TEXT);
        
        // Click handler
        card->onClick([this, section]() {
            openCategorySettings(section);
        });
        
        category_buttons_.push_back(card);
    }

    void createFooter(oaos::ui::Layout* parent) {
        auto footer_layout = parent->createHorizontalLayout();
        footer_layout->setPadding(16);
        footer_layout->setAlignment(oaos::ui::Alignment::CENTER);
        
        // System info
        auto system_info = footer_layout->createLabel("OAOS v1.0.0");
        system_info->setTextSize(12);
        system_info->setTextColor(oaos::ui::Color::SECONDARY_TEXT);
    }

    std::string getCategoryIcon(SettingsCategory category) {
        switch (category) {
            case SettingsCategory::PRIVACY: return "privacy";
            case SettingsCategory::SECURITY: return "security";
            case SettingsCategory::NETWORK: return "wifi";
            case SettingsCategory::DISPLAY: return "display";
            case SettingsCategory::SOUND: return "volume";
            case SettingsCategory::ACCESSIBILITY: return "accessibility";
            case SettingsCategory::DEVELOPER: return "code";
            case SettingsCategory::BACKUP: return "backup";
            case SettingsCategory::ABOUT: return "info";
            default: return "settings";
        }
    }

    void openCategorySettings(const SettingsSection& section) {
        std::cout << "Opening settings for: " << section.title << std::endl;
        
        switch (section.category) {
            case SettingsCategory::PRIVACY:
                showPrivacySettings();
                break;
            case SettingsCategory::SECURITY:
                showSecuritySettings();
                break;
            case SettingsCategory::NETWORK:
                showNetworkSettings();
                break;
            case SettingsCategory::DISPLAY:
                showDisplaySettings();
                break;
            case SettingsCategory::SOUND:
                showSoundSettings();
                break;
            case SettingsCategory::ACCESSIBILITY:
                showAccessibilitySettings();
                break;
            case SettingsCategory::DEVELOPER:
                showDeveloperOptions();
                break;
            case SettingsCategory::BACKUP:
                showBackupSettings();
                break;
            case SettingsCategory::ABOUT:
                showAboutSystem();
                break;
        }
    }

    void showSearchDialog() {
        // TODO: Implement search functionality
        std::cout << "Search dialog not yet implemented" << std::endl;
    }

    void showPrivacySettings() {
        // TODO: Open privacy settings screen
        std::cout << "Opening privacy settings" << std::endl;
    }

    void showSecuritySettings() {
        // TODO: Open security settings screen
        std::cout << "Opening security settings" << std::endl;
    }

    void showNetworkSettings() {
        // TODO: Open network settings screen
        std::cout << "Opening network settings" << std::endl;
    }

    void showDisplaySettings() {
        // TODO: Open display settings screen
        std::cout << "Opening display settings" << std::endl;
    }

    void showSoundSettings() {
        // TODO: Open sound settings screen
        std::cout << "Opening sound settings" << std::endl;
    }

    void showAccessibilitySettings() {
        // TODO: Open accessibility settings screen
        std::cout << "Opening accessibility settings" << std::endl;
    }

    void showDeveloperOptions() {
        // TODO: Open developer options screen
        std::cout << "Opening developer options" << std::endl;
    }

    void showBackupSettings() {
        // TODO: Open backup settings screen
        std::cout << "Opening backup settings" << std::endl;
    }

    void showAboutSystem() {
        // TODO: Open about system screen
        std::cout << "Opening about system" << std::endl;
    }
};

} // namespace ui
} // namespace settings
} // namespace oaos