#pragma once

#include <memory>
#include <string>
#include <vector>
#include <functional>
#include <map>
#include <cstdint>

namespace oaos {
namespace migration {

// Forward declarations
class MigrationManager;
class ContactImporter;
class MessageImporter;
class MediaTransferManager;
class AppDataMigrator;
class MigrationSecurity;

/**
 * Main migration tools application interface
 */
class MigrationApp {
public:
    MigrationApp();
    ~MigrationApp();

    // Application lifecycle
    bool initialize();
    void run();
    void shutdown();

    // Component access
    MigrationManager* getMigrationManager() const { return migration_manager_.get(); }
    ContactImporter* getContactImporter() const { return contact_importer_.get(); }
    MessageImporter* getMessageImporter() const { return message_importer_.get(); }
    MediaTransferManager* getMediaTransferManager() const { return media_transfer_manager_.get(); }
    AppDataMigrator* getAppDataMigrator() const { return app_data_migrator_.get(); }
    MigrationSecurity* getMigrationSecurity() const { return migration_security_.get(); }

private:
    std::unique_ptr<MigrationManager> migration_manager_;
    std::unique_ptr<ContactImporter> contact_importer_;
    std::unique_ptr<MessageImporter> message_importer_;
    std::unique_ptr<MediaTransferManager> media_transfer_manager_;
    std::unique_ptr<AppDataMigrator> app_data_migrator_;
    std::unique_ptr<MigrationSecurity> migration_security_;
    bool initialized_;
};

/**
 * Migration data types
 */
enum class MigrationDataType {
    CONTACTS,
    MESSAGES,
    PHOTOS,
    VIDEOS,
    AUDIO,
    DOCUMENTS,
    APP_DATA,
    SETTINGS,
    ACCOUNTS,
    BOOKMARKS
};

/**
 * Migration source types
 */
enum class MigrationSource {
    ANDROID_BACKUP,
    ANDROID_DEVICE_USB,
    ANDROID_DEVICE_WIFI,
    GOOGLE_TAKEOUT,
    MANUAL_IMPORT
};

/**
 * Migration progress information
 */
struct MigrationProgress {
    MigrationDataType data_type;
    std::string current_item;
    int items_processed;
    int total_items;
    int64_t bytes_processed;
    int64_t total_bytes;
    double percentage;
    bool completed;
    std::string error_message;
};

/**
 * Migration configuration
 */
struct MigrationConfig {
    MigrationSource source;
    std::string source_path;
    std::vector<MigrationDataType> data_types;
    bool encrypt_during_transfer;
    bool verify_integrity;
    bool preserve_timestamps;
    bool skip_duplicates;
    std::string encryption_password;
    std::function<void(const MigrationProgress&)> progress_callback;
};

/**
 * Contact information
 */
struct ContactInfo {
    std::string id;
    std::string display_name;
    std::string given_name;
    std::string family_name;
    std::vector<std::string> phone_numbers;
    std::vector<std::string> email_addresses;
    std::string organization;
    std::string photo_path;
    std::map<std::string, std::string> custom_fields;
    int64_t created_time;
    int64_t modified_time;
};

/**
 * Message information
 */
struct MessageInfo {
    std::string id;
    std::string thread_id;
    std::string sender;
    std::string recipient;
    std::string content;
    std::string message_type; // SMS, MMS
    int64_t timestamp;
    bool is_read;
    bool is_sent;
    std::vector<std::string> attachments;
};

/**
 * Media file information
 */
struct MediaFileInfo {
    std::string source_path;
    std::string destination_path;
    std::string filename;
    std::string mime_type;
    int64_t file_size;
    int64_t created_time;
    int64_t modified_time;
    std::map<std::string, std::string> metadata;
    std::string checksum;
};

/**
 * Application data information
 */
struct AppDataInfo {
    std::string package_name;
    std::string app_name;
    std::string version;
    std::string data_path;
    int64_t data_size;
    bool can_migrate;
    std::string migration_method;
    std::vector<std::string> data_files;
};

/**
 * Migration result
 */
struct MigrationResult {
    MigrationDataType data_type;
    bool success;
    int items_migrated;
    int items_failed;
    int64_t bytes_transferred;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    double duration_seconds;
};

/**
 * Android backup information
 */
struct AndroidBackupInfo {
    std::string backup_path;
    std::string device_name;
    std::string android_version;
    int64_t backup_date;
    int64_t backup_size;
    std::vector<MigrationDataType> available_data;
    bool is_encrypted;
    bool is_valid;
};

} // namespace migration
} // namespace oaos