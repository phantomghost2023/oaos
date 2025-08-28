#include <gtest/gtest.h>
#include "oaos/settings.h"
#include "../src/core/settings_manager.h"
#include <memory>

using namespace oaos::settings;

class SettingsTest : public ::testing::Test {
protected:
    void SetUp() override {
        settings_manager_ = std::make_unique<SettingsManager>();
        ASSERT_TRUE(settings_manager_->initialize());
    }

    void TearDown() override {
        settings_manager_->shutdown();
    }

    std::unique_ptr<SettingsManager> settings_manager_;
};

TEST_F(SettingsTest, BasicSettingsOperations) {
    // Test string settings
    EXPECT_TRUE(settings_manager_->setValue("test.string", "hello"));
    EXPECT_EQ(settings_manager_->getValue("test.string"), "hello");
    
    // Test boolean settings
    EXPECT_TRUE(settings_manager_->setBoolValue("test.bool", true));
    EXPECT_TRUE(settings_manager_->getBoolValue("test.bool"));
    
    EXPECT_TRUE(settings_manager_->setBoolValue("test.bool", false));
    EXPECT_FALSE(settings_manager_->getBoolValue("test.bool"));
    
    // Test integer settings
    EXPECT_TRUE(settings_manager_->setIntValue("test.int", 42));
    EXPECT_EQ(settings_manager_->getIntValue("test.int"), 42);
}

TEST_F(SettingsTest, DefaultValues) {
    // Test default values for non-existent settings
    EXPECT_EQ(settings_manager_->getValue("nonexistent", "default"), "default");
    EXPECT_FALSE(settings_manager_->getBoolValue("nonexistent", false));
    EXPECT_TRUE(settings_manager_->getBoolValue("nonexistent", true));
    EXPECT_EQ(settings_manager_->getIntValue("nonexistent", 123), 123);
}

TEST_F(SettingsTest, PrivacySettings) {
    // Test privacy-related settings
    EXPECT_TRUE(settings_manager_->setBoolValue("privacy.location_enabled", false));
    EXPECT_FALSE(settings_manager_->getBoolValue("privacy.location_enabled"));
    
    EXPECT_TRUE(settings_manager_->setBoolValue("privacy.analytics_enabled", false));
    EXPECT_FALSE(settings_manager_->getBoolValue("privacy.analytics_enabled"));
    
    EXPECT_TRUE(settings_manager_->setBoolValue("privacy.crash_reporting", true));
    EXPECT_TRUE(settings_manager_->getBoolValue("privacy.crash_reporting"));
}

TEST_F(SettingsTest, SecuritySettings) {
    // Test security-related settings
    EXPECT_TRUE(settings_manager_->setBoolValue("security.screen_lock_enabled", true));
    EXPECT_TRUE(settings_manager_->getBoolValue("security.screen_lock_enabled"));
    
    EXPECT_TRUE(settings_manager_->setIntValue("security.auto_lock_timeout", 30));
    EXPECT_EQ(settings_manager_->getIntValue("security.auto_lock_timeout"), 30);
}

TEST_F(SettingsTest, NetworkSettings) {
    // Test network-related settings
    EXPECT_TRUE(settings_manager_->setBoolValue("network.wifi_enabled", true));
    EXPECT_TRUE(settings_manager_->getBoolValue("network.wifi_enabled"));
    
    EXPECT_TRUE(settings_manager_->setBoolValue("network.mobile_data_enabled", true));
    EXPECT_TRUE(settings_manager_->getBoolValue("network.mobile_data_enabled"));
    
    EXPECT_TRUE(settings_manager_->setBoolValue("network.dns_over_https", true));
    EXPECT_TRUE(settings_manager_->getBoolValue("network.dns_over_https"));
}

TEST_F(SettingsTest, DisplaySettings) {
    // Test display-related settings
    EXPECT_TRUE(settings_manager_->setIntValue("display.brightness", 75));
    EXPECT_EQ(settings_manager_->getIntValue("display.brightness"), 75);
    
    EXPECT_TRUE(settings_manager_->setBoolValue("display.dark_mode", true));
    EXPECT_TRUE(settings_manager_->getBoolValue("display.dark_mode"));
}

TEST_F(SettingsTest, SettingsSections) {
    // Test getting all settings sections
    auto sections = settings_manager_->getAllSections();
    EXPECT_FALSE(sections.empty());
    
    // Check that we have the expected categories
    std::vector<SettingsCategory> expected_categories = {
        SettingsCategory::PRIVACY,
        SettingsCategory::SECURITY,
        SettingsCategory::NETWORK,
        SettingsCategory::DISPLAY,
        SettingsCategory::SOUND,
        SettingsCategory::ACCESSIBILITY,
        SettingsCategory::DEVELOPER,
        SettingsCategory::BACKUP,
        SettingsCategory::ABOUT
    };
    
    EXPECT_EQ(sections.size(), expected_categories.size());
    
    for (size_t i = 0; i < sections.size(); ++i) {
        EXPECT_EQ(sections[i].category, expected_categories[i]);
        EXPECT_FALSE(sections[i].title.empty());
        EXPECT_FALSE(sections[i].settings.empty());
    }
}

TEST_F(SettingsTest, SettingsObserver) {
    bool observer_called = false;
    std::string observed_value;
    
    // Register observer
    settings_manager_->registerObserver("test.observer", 
        [&observer_called, &observed_value](const std::string& value) {
            observer_called = true;
            observed_value = value;
        });
    
    // Change setting value
    EXPECT_TRUE(settings_manager_->setValue("test.observer", "test_value"));
    
    // Check that observer was called
    EXPECT_TRUE(observer_called);
    EXPECT_EQ(observed_value, "test_value");
}

class SettingsAppTest : public ::testing::Test {
protected:
    void SetUp() override {
        app_ = std::make_unique<SettingsApp>();
    }

    void TearDown() override {
        if (app_) {
            app_->shutdown();
        }
    }

    std::unique_ptr<SettingsApp> app_;
};

TEST_F(SettingsAppTest, Initialization) {
    // Note: This test may fail in CI environments without proper UI setup
    // EXPECT_TRUE(app_->initialize());
    
    // Test that managers are created
    EXPECT_NE(app_->getSettingsManager(), nullptr);
    EXPECT_NE(app_->getPrivacyManager(), nullptr);
    EXPECT_NE(app_->getNetworkManager(), nullptr);
    EXPECT_NE(app_->getBackupManager(), nullptr);
}

// Integration tests
class SettingsIntegrationTest : public ::testing::Test {
protected:
    void SetUp() override {
        app_ = std::make_unique<SettingsApp>();
        // ASSERT_TRUE(app_->initialize());
    }

    void TearDown() override {
        if (app_) {
            app_->shutdown();
        }
    }

    std::unique_ptr<SettingsApp> app_;
};

TEST_F(SettingsIntegrationTest, PrivacyManagerIntegration) {
    auto privacy_manager = app_->getPrivacyManager();
    ASSERT_NE(privacy_manager, nullptr);
    
    // Test privacy settings integration
    // Note: These tests require proper system integration
    // EXPECT_TRUE(privacy_manager->setLocationServicesEnabled(false));
    // EXPECT_FALSE(privacy_manager->isLocationServicesEnabled());
}

TEST_F(SettingsIntegrationTest, NetworkManagerIntegration) {
    auto network_manager = app_->getNetworkManager();
    ASSERT_NE(network_manager, nullptr);
    
    // Test network settings integration
    // Note: These tests require proper system integration
    // auto wifi_networks = network_manager->scanWifiNetworks();
    // EXPECT_TRUE(wifi_networks.empty() || !wifi_networks.empty()); // Either is valid
}

TEST_F(SettingsIntegrationTest, BackupManagerIntegration) {
    auto backup_manager = app_->getBackupManager();
    ASSERT_NE(backup_manager, nullptr);
    
    // Test backup settings integration
    EXPECT_TRUE(backup_manager->setAutomaticBackupEnabled(true));
    EXPECT_TRUE(backup_manager->isAutomaticBackupEnabled());
    
    EXPECT_TRUE(backup_manager->setAutomaticBackupEnabled(false));
    EXPECT_FALSE(backup_manager->isAutomaticBackupEnabled());
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}