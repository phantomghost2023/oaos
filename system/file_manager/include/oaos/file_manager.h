#pragma once

#include <memory>
#include <string>
#include <vector>
#include <functional>
#include <map>
#include <cstdint>

namespace oaos {
namespace file_manager {

// Forward declarations
class FileSystemManager;
class EncryptionManager;
class FileSharingManager;
class MediaPreviewManager;
class FileSecurityManager;

/**
 * Main file manager application interface
 */
class FileManagerApp {
public:
    FileManagerApp();
    ~FileManagerApp();

    // Application lifecycle
    bool initialize();
    void run();
    void shutdown();

    // Component access
    FileSystemManager* getFileSystemManager() const { return file_system_manager_.get(); }
    EncryptionManager* getEncryptionManager() const { return encryption_manager_.get(); }
    FileSharingManager* getFileSharingManager() const { return file_sharing_manager_.get(); }
    MediaPreviewManager* getMediaPreviewManager() const { return media_preview_manager_.get(); }
    FileSecurityManager* getFileSecurityManager() const { return file_security_manager_.get(); }

private:
    std::unique_ptr<FileSystemManager> file_system_manager_;
    std::unique_ptr<EncryptionManager> encryption_manager_;
    std::unique_ptr<FileSharingManager> file_sharing_manager_;
    std::unique_ptr<MediaPreviewManager> media_preview_manager_;
    std::unique_ptr<FileSecurityManager> file_security_manager_;
    bool initialized_;
};

/**
 * File information structure
 */
struct FileInfo {
    std::string path;
    std::string name;
    std::string extension;
    int64_t size;
    int64_t modified_time;
    int64_t created_time;
    bool is_directory;
    bool is_hidden;
    bool is_encrypted;
    bool is_shared;
    std::string mime_type;
    std::string thumbnail_path;
    uint32_t permissions;
};

/**
 * File operation types
 */
enum class FileOperation {
    COPY,
    MOVE,
    DELETE,
    RENAME,
    ENCRYPT,
    DECRYPT,
    SHARE,
    UNSHARE,
    COMPRESS,
    EXTRACT
};

/**
 * File operation result
 */
struct FileOperationResult {
    bool success;
    std::string error_message;
    std::vector<std::string> affected_files;
    int64_t bytes_processed;
};

/**
 * Storage provider types
 */
enum class StorageProvider {
    LOCAL,
    CLOUD_GENERIC,
    CLOUD_NEXTCLOUD,
    CLOUD_OWNCLOUD,
    ENCRYPTED_LOCAL
};

/**
 * Cloud storage configuration
 */
struct CloudStorageConfig {
    StorageProvider provider;
    std::string name;
    std::string server_url;
    std::string username;
    std::string password_hash;
    bool encryption_enabled;
    std::string encryption_key_hash;
    bool sync_enabled;
    std::string local_sync_path;
};

/**
 * File sharing configuration
 */
struct FileSharingConfig {
    std::string file_path;
    std::vector<std::string> shared_with_users;
    std::vector<std::string> shared_with_apps;
    bool read_only;
    bool temporary_share;
    int64_t expiry_time;
    std::string share_token;
};

/**
 * Media preview capabilities
 */
enum class MediaType {
    IMAGE,
    VIDEO,
    AUDIO,
    DOCUMENT,
    ARCHIVE,
    TEXT,
    UNKNOWN
};

/**
 * Media preview information
 */
struct MediaPreviewInfo {
    MediaType type;
    std::string thumbnail_path;
    std::string preview_path;
    std::map<std::string, std::string> metadata;
    bool can_edit;
    std::vector<std::string> supported_operations;
};

/**
 * File security information
 */
struct FileSecurityInfo {
    bool is_encrypted;
    std::string encryption_algorithm;
    bool has_digital_signature;
    bool signature_valid;
    std::string checksum_md5;
    std::string checksum_sha256;
    bool is_quarantined;
    std::string quarantine_reason;
};

} // namespace file_manager
} // namespace oaos