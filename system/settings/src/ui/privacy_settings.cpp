#include "privacy_settings.h"
#include "oaos/ui_framework.h"
#include "oaos/privacy.h"
#include <iostream>

namespace oaos {
namespace settings {
namespace ui {

class PrivacySettings {
public:
    PrivacySettings(SettingsApp* app) : app_(app), window_(nullptr) {}

    bool initialize() {
        try {
            window_ = oaos::ui::UIContext::getInstance().createWindow(
                "Privacy Settings", 800, 600
            );
            
            if (!window_) {
                return false;
            }

            setupUI();
            loadCurrentSettings();
            return true;

        } catch (const std::exception& e) {
            std::cerr << "Failed to initialize privacy settings: " << e.what() << std::endl;
            return false;
        }
    }

    void show() {
        if (window_) {
            window_->show();
        }
    }

private:
    SettingsApp* app_;
    oaos::ui::Window* window_;
    
    // UI elements
    oaos::ui::Switch* location_switch_;
    oaos::ui::Switch* analytics_switch_;
    oaos::ui::Switch* crash_reporting_switch_;
    oaos::ui::Switch* ad_tracking_switch_;
    oaos::ui::Button* permission_manager_button_;
    oaos::ui::Button* data_usage_button_;
    oaos::ui::Button* privacy_dashboard_button_;

    void setupUI() {
        auto main_layout = window_->createVerticalLayout();
        
        // Header
        createHeader(main_layout);
        
        // Privacy controls
        createPrivacyControls(main_layout);
        
        // Permission management
        createPermissionSection(main_layout);
        
        // Data usage section
        createDataUsageSection(main_layout);
        
        // Footer
        createFooter(main_layout);
    }

    void createHeader(oaos::ui::Layout* parent) {
        auto header_layout = parent->createHorizontalLayout();
        header_layout->setPadding(16);
        
        // Back button
        auto back_button = header_layout->createButton("Back");
        back_button->setIcon("arrow_back");
        back_button->onClick([this]() {
            window_->close();
        });
        
        // Title
        auto title = header_layout->createLabel("Privacy Settings");
        title->setTextSize(20);
        title->setTextWeight(oaos::ui::TextWeight::BOLD);
    }

    void createPrivacyControls(oaos::ui::Layout* parent) {
        auto section = parent->createCard();
        section->setPadding(16);
        section->setMargin(16);
        
        auto section_layout = section->createVerticalLayout();
        
        // Section title
        auto title = section_layout->createLabel("Privacy Controls");
        title->setTextSize(18);
        title->setTextWeight(oaos::ui::TextWeight::MEDIUM);
        title->setMargin(0, 0, 0, 12);
        
        // Location services
        createToggleSetting(
            section_layout,
            "Location Services",
            "Allow apps to access your location",
            location_switch_,
            [this](bool enabled) {
                app_->getSettingsManager()->setBoolValue("privacy.location_enabled", enabled);
                updateLocationServices(enabled);
            }
        );
        
        // Analytics
        createToggleSetting(
            section_layout,
            "Analytics & Diagnostics",
            "Share anonymous usage data to improve OAOS",
            analytics_switch_,
            [this](bool enabled) {
                app_->getSettingsManager()->setBoolValue("privacy.analytics_enabled", enabled);
                updateAnalytics(enabled);
            }
        );
        
        // Crash reporting
        createToggleSetting(
            section_layout,
            "Crash Reporting",
            "Send crash reports to help fix issues",
            crash_reporting_switch_,
            [this](bool enabled) {
                app_->getSettingsManager()->setBoolValue("privacy.crash_reporting", enabled);
                updateCrashReporting(enabled);
            }
        );
        
        // Ad tracking
        createToggleSetting(
            section_layout,
            "Ad Tracking",
            "Allow personalized advertisements",
            ad_tracking_switch_,
            [this](bool enabled) {
                app_->getSettingsManager()->setBoolValue("privacy.ad_tracking", enabled);
                updateAdTracking(enabled);
            }
        );
    }

    void createPermissionSection(oaos::ui::Layout* parent) {
        auto section = parent->createCard();
        section->setPadding(16);
        section->setMargin(16);
        
        auto section_layout = section->createVerticalLayout();
        
        // Section title
        auto title = section_layout->createLabel("App Permissions");
        title->setTextSize(18);
        title->setTextWeight(oaos::ui::TextWeight::MEDIUM);
        title->setMargin(0, 0, 0, 12);
        
        // Permission manager button
        permission_manager_button_ = section_layout->createButton("Manage App Permissions");
        permission_manager_button_->setIcon("apps");
        permission_manager_button_->onClick([this]() {
            openPermissionManager();
        });
        
        // Description
        auto description = section_layout->createLabel(
            "Control which apps can access your camera, microphone, location, and other sensitive data"
        );
        description->setTextSize(14);
        description->setTextColor(oaos::ui::Color::SECONDARY_TEXT);
        description->setMargin(8, 0, 0, 0);
    }

    void createDataUsageSection(oaos::ui::Layout* parent) {
        auto section = parent->createCard();
        section->setPadding(16);
        section->setMargin(16);
        
        auto section_layout = section->createVerticalLayout();
        
        // Section title
        auto title = section_layout->createLabel("Data Usage & Privacy");
        title->setTextSize(18);
        title->setTextWeight(oaos::ui::TextWeight::MEDIUM);
        title->setMargin(0, 0, 0, 12);
        
        // Data usage button
        data_usage_button_ = section_layout->createButton("View Data Usage");
        data_usage_button_->setIcon("data_usage");
        data_usage_button_->onClick([this]() {
            openDataUsageMonitor();
        });
        
        // Privacy dashboard button
        privacy_dashboard_button_ = section_layout->createButton("Privacy Dashboard");
        privacy_dashboard_button_->setIcon("dashboard");
        privacy_dashboard_button_->setMargin(8, 0, 0, 0);
        privacy_dashboard_button_->onClick([this]() {
            openPrivacyDashboard();
        });
        
        // Description
        auto description = section_layout->createLabel(
            "See which apps have accessed your data recently and manage your privacy settings"
        );
        description->setTextSize(14);
        description->setTextColor(oaos::ui::Color::SECONDARY_TEXT);
        description->setMargin(8, 0, 0, 0);
    }

    void createFooter(oaos::ui::Layout* parent) {
        auto footer_layout = parent->createHorizontalLayout();
        footer_layout->setPadding(16);
        footer_layout->setAlignment(oaos::ui::Alignment::CENTER);
        
        auto info_text = footer_layout->createLabel(
            "OAOS is designed to protect your privacy by default"
        );
        info_text->setTextSize(12);
        info_text->setTextColor(oaos::ui::Color::SECONDARY_TEXT);
    }

    void createToggleSetting(
        oaos::ui::Layout* parent,
        const std::string& title,
        const std::string& description,
        oaos::ui::Switch*& switch_widget,
        std::function<void(bool)> callback
    ) {
        auto setting_layout = parent->createHorizontalLayout();
        setting_layout->setPadding(0, 8, 0, 8);
        
        // Text content
        auto text_layout = setting_layout->createVerticalLayout();
        text_layout->setWeight(1);
        
        auto title_label = text_layout->createLabel(title);
        title_label->setTextSize(16);
        title_label->setTextWeight(oaos::ui::TextWeight::MEDIUM);
        
        auto desc_label = text_layout->createLabel(description);
        desc_label->setTextSize(14);
        desc_label->setTextColor(oaos::ui::Color::SECONDARY_TEXT);
        
        // Switch
        switch_widget = setting_layout->createSwitch();
        switch_widget->onToggle(callback);
    }

    void loadCurrentSettings() {
        auto settings_manager = app_->getSettingsManager();
        
        location_switch_->setChecked(
            settings_manager->getBoolValue("privacy.location_enabled", false)
        );
        
        analytics_switch_->setChecked(
            settings_manager->getBoolValue("privacy.analytics_enabled", false)
        );
        
        crash_reporting_switch_->setChecked(
            settings_manager->getBoolValue("privacy.crash_reporting", true)
        );
        
        ad_tracking_switch_->setChecked(
            settings_manager->getBoolValue("privacy.ad_tracking", false)
        );
    }

    void updateLocationServices(bool enabled) {
        try {
            auto privacy_manager = app_->getPrivacyManager();
            privacy_manager->setLocationServicesEnabled(enabled);
            
            std::cout << "Location services " << (enabled ? "enabled" : "disabled") << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "Failed to update location services: " << e.what() << std::endl;
        }
    }

    void updateAnalytics(bool enabled) {
        try {
            auto privacy_manager = app_->getPrivacyManager();
            privacy_manager->setAnalyticsEnabled(enabled);
            
            std::cout << "Analytics " << (enabled ? "enabled" : "disabled") << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "Failed to update analytics: " << e.what() << std::endl;
        }
    }

    void updateCrashReporting(bool enabled) {
        try {
            auto privacy_manager = app_->getPrivacyManager();
            privacy_manager->setCrashReportingEnabled(enabled);
            
            std::cout << "Crash reporting " << (enabled ? "enabled" : "disabled") << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "Failed to update crash reporting: " << e.what() << std::endl;
        }
    }

    void updateAdTracking(bool enabled) {
        try {
            auto privacy_manager = app_->getPrivacyManager();
            privacy_manager->setAdTrackingEnabled(enabled);
            
            std::cout << "Ad tracking " << (enabled ? "enabled" : "disabled") << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "Failed to update ad tracking: " << e.what() << std::endl;
        }
    }

    void openPermissionManager() {
        std::cout << "Opening permission manager..." << std::endl;
        // TODO: Implement permission manager UI
    }

    void openDataUsageMonitor() {
        std::cout << "Opening data usage monitor..." << std::endl;
        // TODO: Implement data usage monitor UI
    }

    void openPrivacyDashboard() {
        std::cout << "Opening privacy dashboard..." << std::endl;
        // TODO: Implement privacy dashboard UI
    }
};

} // namespace ui
} // namespace settings
} // namespace oaos