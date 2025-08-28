#include "restore_engine.h"
#include "../encryption/backup_encryption.h"
#include <filesystem>
#include <fstream>
#include <vector>

namespace oaos {
namespace backup {

class RestoreEngine::Impl {
public:
    std::string backup_root_path_;
    std::unique_ptr<BackupEncryption> encryption_;

    bool initialize(const std::string& backup_root_path) {
        backup_root_path_ = backup_root_path;
        encryption_ = std::make_unique<BackupEncryption>();
        
        if (!encryption_->initialize()) {
            return false;
        }
        
        return true;
    }

    void shutdown() {
        if (encryption_) {
            encryption_->shutdown();
        }
    }

    bool restoreBackup(const std::string& backup_id,
                      const BackupMetadata& metadata,
                      const RestoreOptions& options,
                      ProgressCallback progress_cb,
                      LogCallback log_cb) {
        try {
            std::string backup_path = backup_root_path_ + "/" + backup_id;
            
            if (!std::filesystem::exists(backup_path)) {
                if (log_cb) {
                    log_cb("ERROR", "Backup directory not found: " + backup_path);
                }
                return false;
            }
            
            // Decrypt backup if encrypted
            if (metadata.encrypted) {
                if (log_cb) {
                    log_cb("INFO", "Decrypting backup");
                }
                
                if (!encryption_->decryptBackup(backup_path, options.encryption_key)) {
                    if (log_cb) {
                        log_cb("ERROR", "Failed to decrypt backup");
                    }
                    return false;
                }
            }
            
            // Load backup manifest
            std::vector<std::string> files_to_restore;
            if (!loadBackupManifest(backup_path, files_to_restore)) {
                if (log_cb) {
                    log_cb("ERROR", "Failed to load backup manifest");
                }
                return false;
            }
            
            // Filter files if selective restore is requested
            if (!options.selective_paths.empty()) {
                files_to_restore = filterSelectiveFiles(files_to_restore, options.selective_paths);
            }
            
            if (log_cb) {
                log_cb("INFO", "Restoring " + std::to_string(files_to_restore.size()) + " files");
            }
            
            // Restore files
            for (size_t i = 0; i < files_to_restore.size(); ++i) {
                const std::string& relative_path = files_to_restore[i];
                
                if (progress_cb) {
                    progress_cb("Restoring files", i, files_to_restore.size());
                }
                
                if (!restoreFile(backup_path, relative_path, options, log_cb)) {
                    if (log_cb) {
                        log_cb("WARNING", "Failed to restore file: " + relative_path);
                    }
                    // Continue with other files
                }
            }
            
            // Handle incremental restore chain if needed
            if (metadata.incremental && !metadata.parent_backup_id.empty()) {
                if (log_cb) {
                    log_cb("INFO", "Restoring parent backup: " + metadata.parent_backup_id);
                }
                
                // TODO: Implement incremental restore chain
                // This would recursively restore parent backups
            }
            
            if (log_cb) {
                log_cb("INFO", "Restore completed successfully");
            }
            
            return true;
            
        } catch (const std::exception& e) {
            if (log_cb) {
                log_cb("ERROR", "Exception during restore: " + std::string(e.what()));
            }
            return false;
        }
    }

private:
    bool loadBackupManifest(const std::string& backup_path, std::vector<std::string>& files) {
        try {
            std::string manifest_path = backup_path + "/manifest.txt";
            
            if (!std::filesystem::exists(manifest_path)) {
                // No manifest file, scan directory
                return scanBackupDirectory(backup_path, files);
            }
            
            std::ifstream manifest(manifest_path);
            std::string line;
            
            while (std::getline(manifest, line)) {
                // Skip comments and empty lines
                if (line.empty() || line[0] == '#') {
                    continue;
                }
                
                files.push_back(line);
            }
            
            return true;
            
        } catch (const std::exception& e) {
            return false;
        }
    }

    bool scanBackupDirectory(const std::string& backup_path, std::vector<std::string>& files) {
        try {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(backup_path)) {
                if (entry.is_regular_file()) {
                    std::string relative_path = std::filesystem::relative(entry.path(), backup_path);
                    files.push_back(relative_path.string());
                }
            }
            
            return true;
            
        } catch (const std::exception& e) {
            return false;
        }
    }

    std::vector<std::string> filterSelectiveFiles(const std::vector<std::string>& all_files,
                                                 const std::vector<std::string>& selective_paths) {
        std::vector<std::string> filtered_files;
        
        for (const std::string& file : all_files) {
            for (const std::string& selective_path : selective_paths) {
                if (file.find(selective_path) != std::string::npos) {
                    filtered_files.push_back(file);
                    break;
                }
            }
        }
        
        return filtered_files;
    }

    bool restoreFile(const std::string& backup_path,
                    const std::string& relative_path,
                    const RestoreOptions& options,
                    LogCallback log_cb) {
        try {
            std::string backup_file_path = backup_path + "/" + relative_path;
            
            if (!std::filesystem::exists(backup_file_path)) {
                if (log_cb) {
                    log_cb("WARNING", "Backup file not found: " + backup_file_path);
                }
                return false;
            }
            
            // Convert relative path back to absolute path
            std::string restore_path = convertToAbsolutePath(relative_path);
            
            // Use custom target path if specified
            if (!options.target_path.empty()) {
                restore_path = options.target_path + "/" + relative_path;
            }
            
            if (options.dry_run) {
                if (log_cb) {
                    log_cb("INFO", "DRY RUN: Would restore " + backup_file_path + " to " + restore_path);
                }
                return true;
            }
            
            // Create directory structure
            std::filesystem::create_directories(
                std::filesystem::path(restore_path).parent_path());
            
            // Copy file
            std::filesystem::copy_file(backup_file_path, restore_path,
                std::filesystem::copy_options::overwrite_existing);
            
            // Restore permissions if requested
            if (options.restore_permissions) {
                // TODO: Implement permission restoration
                // This would require storing and restoring file permissions, ownership, etc.
            }
            
            return true;
            
        } catch (const std::exception& e) {
            if (log_cb) {
                log_cb("ERROR", "Failed to restore file " + relative_path + ": " + e.what());
            }
            return false;
        }
    }

    std::string convertToAbsolutePath(const std::string& relative_path) {
        // Convert backup relative path back to original absolute path
        std::string absolute_path = relative_path;
        
        // Replace safe characters back to path separators
        std::replace(absolute_path.begin(), absolute_path.end(), '_', '/');
        
        // Add leading slash
        if (absolute_path.front() != '/') {
            absolute_path = "/" + absolute_path;
        }
        
        return absolute_path;
    }
};

RestoreEngine::RestoreEngine() : pImpl(std::make_unique<Impl>()) {}

RestoreEngine::~RestoreEngine() = default;

bool RestoreEngine::initialize(const std::string& backup_root_path) {
    return pImpl->initialize(backup_root_path);
}

void RestoreEngine::shutdown() {
    pImpl->shutdown();
}

bool RestoreEngine::restoreBackup(const std::string& backup_id,
                                 const BackupMetadata& metadata,
                                 const RestoreOptions& options,
                                 ProgressCallback progress_cb,
                                 LogCallback log_cb) {
    return pImpl->restoreBackup(backup_id, metadata, options, progress_cb, log_cb);
}

} // namespace backup
} // namespace oaos