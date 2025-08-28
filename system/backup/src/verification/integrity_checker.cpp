#include "integrity_checker.h"
#include <filesystem>
#include <fstream>
#include <openssl/sha.h>
#include <iomanip>
#include <sstream>

namespace oaos {
namespace backup {

class IntegrityChecker::Impl {
public:
    bool initialize() {
        return true;
    }

    void shutdown() {
        // Nothing to cleanup
    }

    bool verifyBackup(const std::string& backup_id, 
                     const BackupMetadata& metadata,
                     LogCallback log_cb) {
        try {
            if (log_cb) {
                log_cb("INFO", "Starting backup integrity verification for: " + backup_id);
            }
            
            // Verify backup directory exists
            std::string backup_path = "/data/backups/" + backup_id; // TODO: Make configurable
            if (!std::filesystem::exists(backup_path)) {
                if (log_cb) {
                    log_cb("ERROR", "Backup directory not found: " + backup_path);
                }
                return false;
            }
            
            // Verify backup size
            uint64_t actual_size = calculateDirectorySize(backup_path);
            if (actual_size != metadata.compressed_size_bytes) {
                if (log_cb) {
                    log_cb("WARNING", "Backup size mismatch. Expected: " + 
                          std::to_string(metadata.compressed_size_bytes) + 
                          ", Actual: " + std::to_string(actual_size));
                }
                // Don't fail on size mismatch, just warn
            }
            
            // Verify backup checksum
            if (!metadata.checksum.empty()) {
                std::string actual_checksum = calculateBackupChecksum(backup_path);
                if (actual_checksum != metadata.checksum) {
                    if (log_cb) {
                        log_cb("ERROR", "Backup checksum mismatch. Expected: " + 
                              metadata.checksum + ", Actual: " + actual_checksum);
                    }
                    return false;
                }
            }
            
            // Verify manifest file exists
            std::string manifest_path = backup_path + "/manifest.txt";
            if (!std::filesystem::exists(manifest_path)) {
                if (log_cb) {
                    log_cb("WARNING", "Backup manifest not found: " + manifest_path);
                }
                // Don't fail if manifest is missing, just warn
            } else {
                if (!verifyManifest(manifest_path, backup_path, log_cb)) {
                    if (log_cb) {
                        log_cb("ERROR", "Backup manifest verification failed");
                    }
                    return false;
                }
            }
            
            // Verify individual files if not encrypted
            if (!metadata.encrypted) {
                if (!verifyBackupFiles(backup_path, log_cb)) {
                    if (log_cb) {
                        log_cb("ERROR", "Backup file verification failed");
                    }
                    return false;
                }
            } else {
                if (log_cb) {
                    log_cb("INFO", "Skipping individual file verification for encrypted backup");
                }
            }
            
            if (log_cb) {
                log_cb("INFO", "Backup integrity verification completed successfully");
            }
            
            return true;
            
        } catch (const std::exception& e) {
            if (log_cb) {
                log_cb("ERROR", "Exception during backup verification: " + std::string(e.what()));
            }
            return false;
        }
    }

private:
    uint64_t calculateDirectorySize(const std::string& directory_path) {
        uint64_t total_size = 0;
        
        try {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(directory_path)) {
                if (entry.is_regular_file()) {
                    total_size += entry.file_size();
                }
            }
        } catch (const std::exception& e) {
            // Return partial size on error
        }
        
        return total_size;
    }

    std::string calculateBackupChecksum(const std::string& backup_path) {
        try {
            SHA256_CTX sha256_ctx;
            SHA256_Init(&sha256_ctx);
            
            // Calculate checksum of all files in sorted order for consistency
            std::vector<std::string> file_paths;
            for (const auto& entry : std::filesystem::recursive_directory_iterator(backup_path)) {
                if (entry.is_regular_file()) {
                    file_paths.push_back(entry.path().string());
                }
            }
            
            std::sort(file_paths.begin(), file_paths.end());
            
            for (const std::string& file_path : file_paths) {
                std::string file_checksum = calculateFileChecksum(file_path);
                SHA256_Update(&sha256_ctx, file_checksum.c_str(), file_checksum.length());
            }
            
            unsigned char hash[SHA256_DIGEST_LENGTH];
            SHA256_Final(hash, &sha256_ctx);
            
            std::stringstream ss;
            for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i) {
                ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
            }
            
            return ss.str();
            
        } catch (const std::exception& e) {
            return "";
        }
    }

    std::string calculateFileChecksum(const std::string& file_path) {
        try {
            std::ifstream file(file_path, std::ios::binary);
            if (!file.is_open()) {
                return "";
            }
            
            SHA256_CTX sha256_ctx;
            SHA256_Init(&sha256_ctx);
            
            const int BUFFER_SIZE = 4096;
            char buffer[BUFFER_SIZE];
            
            while (file.read(buffer, BUFFER_SIZE) || file.gcount() > 0) {
                SHA256_Update(&sha256_ctx, buffer, file.gcount());
            }
            
            unsigned char hash[SHA256_DIGEST_LENGTH];
            SHA256_Final(hash, &sha256_ctx);
            
            std::stringstream ss;
            for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i) {
                ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
            }
            
            return ss.str();
            
        } catch (const std::exception& e) {
            return "";
        }
    }

    bool verifyManifest(const std::string& manifest_path, 
                       const std::string& backup_path,
                       LogCallback log_cb) {
        try {
            std::ifstream manifest(manifest_path);
            std::string line;
            int file_count = 0;
            int verified_files = 0;
            
            while (std::getline(manifest, line)) {
                // Skip comments and empty lines
                if (line.empty() || line[0] == '#') {
                    continue;
                }
                
                file_count++;
                
                // Check if file exists in backup
                std::string backup_file_path = backup_path + "/" + line;
                if (std::filesystem::exists(backup_file_path)) {
                    verified_files++;
                } else {
                    if (log_cb) {
                        log_cb("WARNING", "Manifest file not found in backup: " + line);
                    }
                }
            }
            
            if (log_cb) {
                log_cb("INFO", "Manifest verification: " + std::to_string(verified_files) + 
                      "/" + std::to_string(file_count) + " files verified");
            }
            
            // Allow some missing files (they might have been excluded or failed to backup)
            double verification_ratio = static_cast<double>(verified_files) / file_count;
            return verification_ratio >= 0.95; // 95% of files must be present
            
        } catch (const std::exception& e) {
            if (log_cb) {
                log_cb("ERROR", "Failed to verify manifest: " + std::string(e.what()));
            }
            return false;
        }
    }

    bool verifyBackupFiles(const std::string& backup_path, LogCallback log_cb) {
        try {
            int total_files = 0;
            int verified_files = 0;
            
            for (const auto& entry : std::filesystem::recursive_directory_iterator(backup_path)) {
                if (entry.is_regular_file()) {
                    total_files++;
                    
                    // Skip manifest and metadata files
                    std::string filename = entry.path().filename().string();
                    if (filename == "manifest.txt" || filename.find("metadata") != std::string::npos) {
                        verified_files++;
                        continue;
                    }
                    
                    // Verify file is readable
                    std::ifstream file(entry.path(), std::ios::binary);
                    if (file.is_open()) {
                        // Try to read first few bytes
                        char buffer[1024];
                        file.read(buffer, sizeof(buffer));
                        if (file.gcount() >= 0) {
                            verified_files++;
                        }
                    }
                }
            }
            
            if (log_cb) {
                log_cb("INFO", "File verification: " + std::to_string(verified_files) + 
                      "/" + std::to_string(total_files) + " files verified");
            }
            
            // All files should be readable
            return verified_files == total_files;
            
        } catch (const std::exception& e) {
            if (log_cb) {
                log_cb("ERROR", "Failed to verify backup files: " + std::string(e.what()));
            }
            return false;
        }
    }
};

IntegrityChecker::IntegrityChecker() : pImpl(std::make_unique<Impl>()) {}

IntegrityChecker::~IntegrityChecker() = default;

bool IntegrityChecker::initialize() {
    return pImpl->initialize();
}

void IntegrityChecker::shutdown() {
    pImpl->shutdown();
}

bool IntegrityChecker::verifyBackup(const std::string& backup_id, 
                                   const BackupMetadata& metadata,
                                   LogCallback log_cb) {
    return pImpl->verifyBackup(backup_id, metadata, log_cb);
}

} // namespace backup
} // namespace oaos