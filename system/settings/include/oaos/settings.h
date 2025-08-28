#pragma once

#include <memory>
#include <string>
#include <vector>
#include <functional>
#include <map>

namespace oaos {
namespace settings {

// Forward declarations
class SettingsManager;
class PrivacyManager;
class NetworkManager;
class BackupManager;

/**
 * Main settings application interface
 */
class SettingsApp {
public:
    SettingsApp();
    ~SettingsApp();

    // Application lifecycle
    bool initialize();
    void run();
    void shutdown();

    // Settings management
    SettingsManager* getSettingsManager() const { return settings_manager_.get(); }
    PrivacyManager* getPrivacyManager() const { return privacy_manager_.get(); }
    NetworkManager* getNetworkManager() const { return network_manager_.get(); }
    BackupManager* getBackupManager() const { return backup_manager_.get(); }

private:
    std::unique_ptr<SettingsManager> settings_manager_;
    std::unique_ptr<PrivacyManager> privacy_manager_;
    std::unique_ptr<NetworkManager> network_manager_;
    std::unique_ptr<BackupManager> backup_manager_;
    bool initialized_;
};

/**
 * Settings categories and sections
 */
enum class SettingsCategory {
    PRIVACY,
    SECURITY,
    NETWORK,
    DISPLAY,
    SOUND,
    ACCESSIBILITY,
    DEVELOPER,
    BACKUP,
    ABOUT
};

/**
 * Setting value types
 */
enum class SettingType {
    BOOLEAN,
    INTEGER,
    STRING,
    ENUM,
    LIST
};

/**
 * Individual setting definition
 */
struct Setting {
    std::string key;
    std::string title;
    std::string description;
    SettingType type;
    std::string default_value;
    std::vector<std::string> enum_values;
    bool requires_restart;
    std::function<bool(const std::string&)> validator;
};

/**
 * Settings section containing related settings
 */
struct SettingsSection {
    std::string id;
    std::string title;
    std::string description;
    std::vector<Setting> settings;
    SettingsCategory category;
};

} // namespace settings
} // namespace oaos