#pragma once

#include "oaos/file_manager.h"
#include <string>
#include <vector>
#include <map>

namespace oaos {
namespace file_manager {

/**
 * Secure file sharing manager
 */
class FileSharingManager {
public:
    FileSharingManager();
    ~FileSharingManager() = default;

    // Lifecycle
    bool initialize();
    void shutdown();

    // File sharing operations
    std::string shareFile(const std::string& file_path, const FileSharingConfig& config);
    bool unshareFile(const std::string& share_token);
    std::vector<ShareRecord> getActiveShares();
    std::vector<ShareRecord> getSharedFiles(const std::string& file_path);

    // Access control
    bool canAccessSharedFile(const std::string& share_token, const std::string& user_id);
    bool canModifySharedFile(const std::string& share_token, const std::string& user_id);
    void recordShareAccess(const std::string& share_token, const std::string& user_id);

    // Permission management
    bool requestFileSharePermission(const std::string& file_path, 
                                   const std::vector<std::string>& target_users);

    // Secure sharing features
    std::string createSecureShare(const std::string& file_path, 
                                 const std::string& password,
                                 int expiry_hours = 24);
    bool validateSharePassword(const std::string& share_token, const std::string& password);

    // Statistics
    struct ShareStatistics {
        int total_active_shares;
        int total_accesses;
        int expired_shares_cleaned;
        std::map<std::string, int> most_shared_files;
        std::map<std::string, int> most_active_users;
    };
    ShareStatistics getShareStatistics();

private:
    struct ShareRecord {
        std::string file_path;
        std::string share_token;
        std::vector<std::string> shared_with_users;
        std::vector<std::string> shared_with_apps;
        bool read_only = true;
        bool temporary_share = false;
        int64_t expiry_time = 0;
        int64_t created_time = 0;
        int64_t last_accessed_time = 0;
        std::string last_accessed_by;
        int access_count = 0;
        bool password_protected = false;
        std::string password_hash;
    };

    std::map<std::string, ShareRecord> active_shares_;
    std::string shares_config_path_;

    std::string generateShareToken();
    int64_t getCurrentTimestamp();
    bool hasSharePermission(const std::string& file_path);
    void cleanupExpiredShares();
    void logSharingActivity(const std::string& action, const std::string& file_path,
                           const std::vector<std::string>& users);
    bool showSharingConsentDialog(const std::string& file_path,
                                 const std::vector<std::string>& target_users);
    std::string hashPassword(const std::string& password);
    void loadSharingConfiguration();
    void loadActiveShares();
    void saveActiveShares();
};

} // namespace file_manager
} // namespace oaos