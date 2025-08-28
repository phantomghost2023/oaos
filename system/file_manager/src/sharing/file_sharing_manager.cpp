#include "file_sharing_manager.h"
#include "oaos/privacy.h"
#include <iostream>
#include <fstream>
#include <random>
#include <chrono>
#include <json/json.h>

namespace oaos {
namespace file_manager {

class FileSharingManager {
public:
    FileSharingManager() = default;

    bool initialize() {
        try {
            loadSharingConfiguration();
            loadActiveShares();
            return true;
        } catch (const std::exception& e) {
            std::cerr << "Failed to initialize file sharing manager: " << e.what() << std::endl;
            return false;
        }
    }

    void shutdown() {
        saveActiveShares();
    }

    // File sharing operations
    std::string shareFile(const std::string& file_path, const FileSharingConfig& config) {
        try {
            // Check if user has permission to share this file
            if (!hasSharePermission(file_path)) {
                std::cerr << "No permission to share file: " << file_path << std::endl;
                return "";
            }

            // Generate unique share token
            std::string share_token = generateShareToken();

            // Create share record
            ShareRecord record;
            record.file_path = file_path;
            record.share_token = share_token;
            record.shared_with_users = config.shared_with_users;
            record.shared_with_apps = config.shared_with_apps;
            record.read_only = config.read_only;
            record.temporary_share = config.temporary_share;
            record.expiry_time = config.expiry_time;
            record.created_time = getCurrentTimestamp();
            record.access_count = 0;

            // Store share record
            active_shares_[share_token] = record;
            saveActiveShares();

            // Log sharing activity for privacy audit
            logSharingActivity("SHARE_CREATED", file_path, config.shared_with_users);

            std::cout << "File shared successfully: " << file_path 
                      << " (token: " << share_token << ")" << std::endl;
            
            return share_token;

        } catch (const std::exception& e) {
            std::cerr << "Failed to share file: " << e.what() << std::endl;
            return "";
        }
    }

    bool unshareFile(const std::string& share_token) {
        try {
            auto it = active_shares_.find(share_token);
            if (it == active_shares_.end()) {
                std::cerr << "Share token not found: " << share_token << std::endl;
                return false;
            }

            // Log unsharing activity
            logSharingActivity("SHARE_REMOVED", it->second.file_path, 
                             it->second.shared_with_users);

            // Remove share record
            active_shares_.erase(it);
            saveActiveShares();

            std::cout << "File unshared successfully: " << share_token << std::endl;
            return true;

        } catch (const std::exception& e) {
            std::cerr << "Failed to unshare file: " << e.what() << std::endl;
            return false;
        }
    }

    std::vector<ShareRecord> getActiveShares() {
        std::vector<ShareRecord> shares;
        
        // Clean up expired shares first
        cleanupExpiredShares();

        for (const auto& [token, record] : active_shares_) {
            shares.push_back(record);
        }

        return shares;
    }

    std::vector<ShareRecord> getSharedFiles(const std::string& file_path) {
        std::vector<ShareRecord> shares;

        for (const auto& [token, record] : active_shares_) {
            if (record.file_path == file_path) {
                shares.push_back(record);
            }
        }

        return shares;
    }

    // Access control
    bool canAccessSharedFile(const std::string& share_token, const std::string& user_id) {
        auto it = active_shares_.find(share_token);
        if (it == active_shares_.end()) {
            return false;
        }

        const ShareRecord& record = it->second;

        // Check if share has expired
        if (record.temporary_share && record.expiry_time > 0) {
            if (getCurrentTimestamp() > record.expiry_time) {
                return false;
            }
        }

        // Check if user is in the allowed list
        if (!record.shared_with_users.empty()) {
            auto user_it = std::find(record.shared_with_users.begin(), 
                                   record.shared_with_users.end(), user_id);
            if (user_it == record.shared_with_users.end()) {
                return false;
            }
        }

        return true;
    }

    bool canModifySharedFile(const std::string& share_token, const std::string& user_id) {
        if (!canAccessSharedFile(share_token, user_id)) {
            return false;
        }

        auto it = active_shares_.find(share_token);
        return it != active_shares_.end() && !it->second.read_only;
    }

    // Share access tracking
    void recordShareAccess(const std::string& share_token, const std::string& user_id) {
        auto it = active_shares_.find(share_token);
        if (it != active_shares_.end()) {
            it->second.access_count++;
            it->second.last_accessed_time = getCurrentTimestamp();
            it->second.last_accessed_by = user_id;

            // Log access for privacy audit
            logSharingActivity("SHARE_ACCESSED", it->second.file_path, {user_id});
        }
    }

    // Permission management integration
    bool requestFileSharePermission(const std::string& file_path, 
                                   const std::vector<std::string>& target_users) {
        try {
            // Check with privacy manager if sharing is allowed
            for (const auto& user : target_users) {
                if (!privacy::canShareFileWithUser(file_path, user)) {
                    std::cerr << "Privacy policy prevents sharing with user: " << user << std::endl;
                    return false;
                }
            }

            // Show user consent dialog for sharing
            return showSharingConsentDialog(file_path, target_users);

        } catch (const std::exception& e) {
            std::cerr << "Failed to request share permission: " << e.what() << std::endl;
            return false;
        }
    }

    // Secure sharing features
    std::string createSecureShare(const std::string& file_path, 
                                 const std::string& password,
                                 int expiry_hours = 24) {
        try {
            FileSharingConfig config;
            config.temporary_share = true;
            config.expiry_time = getCurrentTimestamp() + (expiry_hours * 3600);
            config.read_only = true;

            std::string share_token = shareFile(file_path, config);
            if (share_token.empty()) {
                return "";
            }

            // Add password protection
            auto it = active_shares_.find(share_token);
            if (it != active_shares_.end()) {
                it->second.password_protected = true;
                it->second.password_hash = hashPassword(password);
            }

            return share_token;

        } catch (const std::exception& e) {
            std::cerr << "Failed to create secure share: " << e.what() << std::endl;
            return "";
        }
    }

    bool validateSharePassword(const std::string& share_token, const std::string& password) {
        auto it = active_shares_.find(share_token);
        if (it == active_shares_.end() || !it->second.password_protected) {
            return false;
        }

        return it->second.password_hash == hashPassword(password);
    }

    // Share statistics
    struct ShareStatistics {
        int total_active_shares;
        int total_accesses;
        int expired_shares_cleaned;
        std::map<std::string, int> most_shared_files;
        std::map<std::string, int> most_active_users;
    };

    ShareStatistics getShareStatistics() {
        ShareStatistics stats;
        stats.total_active_shares = active_shares_.size();
        stats.total_accesses = 0;
        stats.expired_shares_cleaned = 0;

        for (const auto& [token, record] : active_shares_) {
            stats.total_accesses += record.access_count;
            
            // Count file shares
            stats.most_shared_files[record.file_path]++;
            
            // Count user activity
            if (!record.last_accessed_by.empty()) {
                stats.most_active_users[record.last_accessed_by]++;
            }
        }

        return stats;
    }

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
    std::string shares_config_path_ = "/data/system/file_shares.json";

    std::string generateShareToken() {
        const std::string charset = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
        const int token_length = 32;

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, charset.size() - 1);

        std::string token;
        for (int i = 0; i < token_length; ++i) {
            token += charset[dis(gen)];
        }

        return token;
    }

    int64_t getCurrentTimestamp() {
        return std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count();
    }

    bool hasSharePermission(const std::string& file_path) {
        // Check file permissions and privacy settings
        try {
            return privacy::canShareFile(file_path);
        } catch (const std::exception&) {
            return false;
        }
    }

    void cleanupExpiredShares() {
        int64_t current_time = getCurrentTimestamp();
        
        auto it = active_shares_.begin();
        while (it != active_shares_.end()) {
            if (it->second.temporary_share && 
                it->second.expiry_time > 0 && 
                current_time > it->second.expiry_time) {
                
                logSharingActivity("SHARE_EXPIRED", it->second.file_path, 
                                 it->second.shared_with_users);
                it = active_shares_.erase(it);
            } else {
                ++it;
            }
        }
    }

    void logSharingActivity(const std::string& action, const std::string& file_path,
                           const std::vector<std::string>& users) {
        try {
            privacy::logDataAccess("file_sharing", action, file_path, users);
        } catch (const std::exception& e) {
            std::cerr << "Failed to log sharing activity: " << e.what() << std::endl;
        }
    }

    bool showSharingConsentDialog(const std::string& file_path,
                                 const std::vector<std::string>& target_users) {
        // TODO: Implement UI consent dialog
        std::cout << "Sharing consent requested for: " << file_path << std::endl;
        std::cout << "Target users: ";
        for (const auto& user : target_users) {
            std::cout << user << " ";
        }
        std::cout << std::endl;
        
        // For now, assume consent is granted
        return true;
    }

    std::string hashPassword(const std::string& password) {
        // Simple hash for demonstration - in production, use proper password hashing
        std::hash<std::string> hasher;
        return std::to_string(hasher(password));
    }

    void loadSharingConfiguration() {
        // Load sharing configuration from system settings
    }

    void loadActiveShares() {
        try {
            if (!std::filesystem::exists(shares_config_path_)) {
                return;
            }

            std::ifstream file(shares_config_path_);
            Json::Value root;
            file >> root;

            for (const auto& share_json : root["shares"]) {
                ShareRecord record;
                record.file_path = share_json["file_path"].asString();
                record.share_token = share_json["share_token"].asString();
                record.read_only = share_json["read_only"].asBool();
                record.temporary_share = share_json["temporary_share"].asBool();
                record.expiry_time = share_json["expiry_time"].asInt64();
                record.created_time = share_json["created_time"].asInt64();
                record.access_count = share_json["access_count"].asInt();

                // Load shared users
                for (const auto& user : share_json["shared_with_users"]) {
                    record.shared_with_users.push_back(user.asString());
                }

                active_shares_[record.share_token] = record;
            }

        } catch (const std::exception& e) {
            std::cerr << "Failed to load active shares: " << e.what() << std::endl;
        }
    }

    void saveActiveShares() {
        try {
            Json::Value root;
            Json::Value shares_array(Json::arrayValue);

            for (const auto& [token, record] : active_shares_) {
                Json::Value share_json;
                share_json["file_path"] = record.file_path;
                share_json["share_token"] = record.share_token;
                share_json["read_only"] = record.read_only;
                share_json["temporary_share"] = record.temporary_share;
                share_json["expiry_time"] = record.expiry_time;
                share_json["created_time"] = record.created_time;
                share_json["access_count"] = record.access_count;

                Json::Value users_array(Json::arrayValue);
                for (const auto& user : record.shared_with_users) {
                    users_array.append(user);
                }
                share_json["shared_with_users"] = users_array;

                shares_array.append(share_json);
            }

            root["shares"] = shares_array;

            std::filesystem::create_directories(
                std::filesystem::path(shares_config_path_).parent_path()
            );
            
            std::ofstream file(shares_config_path_);
            file << root;

        } catch (const std::exception& e) {
            std::cerr << "Failed to save active shares: " << e.what() << std::endl;
        }
    }
};

} // namespace file_manager
} // namespace oaos