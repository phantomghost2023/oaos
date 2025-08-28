#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <map>

namespace oaos {
namespace backup {

// Forward declarations
class BackupEngine;
class RestoreEngine;
class IntegrityChecker;

// Data structures
struct BackupMetadata {
    std::string backup_id;
    std::string name;
    std::chrono::system_clock::time_point timestamp;
    uint64_t size_bytes;
    uint64_t compressed_size_bytes;
    bool encrypted;
    bool incremental;
    std::string parent_backup_id;  // For incremental backups
    std::string checksum;
    std::map<std::string, std::string> custom_metadata;
};

struct BackupOptions {
    bool encrypt = true;
    std::string encryption_key;
    bool incremental = true;
    bool compress = true;
    bool enable_deduplication = true;
    std::vector<std::string> include_paths;
    std::vector<std::string> exclude_patterns;
    bool include_system_data = true;
    bool include_user_data = true;
    bool include_app_data = true;
    std::string cloud_provider;  // Empty for local only
    std::map<std::string, std::string> cloud_config;
};

struct RestoreOptions {
    std::string encryption_key;
    std::string target_path;
    bool verify_integrity = true;
    bool restore_permissions = true;
    std::vector<std::string> selective_paths;  // Empty for full restore
    bool dry_run = false;
};

struct CloudBackupConfig {
    std::string provider_name;
    std::string endpoint_url;
    std::string access_key;
    std::string secret_key;
    std::string bucket_name;
    bool encrypt_in_transit = true;
    bool encrypt_at_rest = true;
    std::map<std::string, std::string> provider_specific_config;
};

// Progress callback types
using ProgressCallback = std::function<void(const std::string& operation, 
                                          uint64_t current, 
                                          uint64_t total)>;

using LogCallback = std::function<void(const std::string& level, 
                                     const std::string& message)>;

// Main backup manager class
class BackupManager {
public:
    BackupManager();
    ~BackupManager();

    // Initialization
    bool initialize(const std::string& backup_root_path);
    void shutdown();

    // Backup operations
    std::string createBackup(const BackupOptions& options, 
                           ProgressCallback progress_cb = nullptr,
                           LogCallback log_cb = nullptr);
    
    bool deleteBackup(const std::string& backup_id);
    std::vector<BackupMetadata> listBackups();
    BackupMetadata getBackupMetadata(const std::string& backup_id);

    // Restore operations
    bool restoreBackup(const std::string& backup_id, 
                      const RestoreOptions& options,
                      ProgressCallback progress_cb = nullptr,
                      LogCallback log_cb = nullptr);

    // Verification
    bool verifyBackup(const std::string& backup_id,
                     LogCallback log_cb = nullptr);

    // Cloud backup operations
    bool uploadBackupToCloud(const std::string& backup_id,
                           const CloudBackupConfig& cloud_config,
                           ProgressCallback progress_cb = nullptr);
    
    bool downloadBackupFromCloud(const std::string& backup_id,
                                const CloudBackupConfig& cloud_config,
                                ProgressCallback progress_cb = nullptr);

    std::vector<std::string> listCloudBackups(const CloudBackupConfig& cloud_config);

    // Automatic backup management
    bool scheduleAutomaticBackup(const BackupOptions& options,
                               std::chrono::seconds interval);
    bool cancelAutomaticBackup();
    bool isAutomaticBackupEnabled();

    // Cleanup operations
    bool cleanupOldBackups(int max_backups_to_keep);
    bool cleanupBackupsOlderThan(std::chrono::system_clock::time_point cutoff_time);

    // Statistics
    uint64_t getTotalBackupSize();
    uint64_t getAvailableSpace();

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

// Utility functions
std::string generateBackupId();
std::string calculateFileChecksum(const std::string& file_path);
bool isPathExcluded(const std::string& path, const std::vector<std::string>& exclude_patterns);

} // namespace backup
} // namespace oaos