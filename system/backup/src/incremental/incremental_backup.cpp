#include "incremental_backup.h"
#include "oaos/backup.h"
#include <filesystem>
#include <fstream>
#include <json/json.h>
#include <openssl/sha.h>
#include <iomanip>
#include <sstream>

namespace oaos {
namespace backup {

class IncrementalBackup::Impl {
public:
    std::string backup_root_path_;
    std::string metadata_path_;

    bool initialize(const std::string& backup_root_path) {
        backup_root_path_ = backup_root_path;
        metadata_path_ = backup_root_path + "/incremental_metadata";
        
        try {
            std::filesystem::create_directories(metadata_path_);
            return true;
        } catch (const std::exception& e) {
            return false;
        }
    }

    void shutdown() {
        // Nothing to cleanup
    }

    std::string findLatestBackup() {
        try {
            std::string latest_backup_id;
            std::chrono::system_clock::time_point latest_time{};
            
            // Look for backup metadata files
            for (const auto& entry : std::filesystem::directory_iterator(metadata_path_)) {
                if (entry.path().extension() == ".json") {
                    std::string backup_id = entry.path().stem().string();
                    
                    // Load backup metadata to get timestamp
                    Json::Value root;
                    std::ifstream file(entry.path());
                    if (file >> root) {
                        int64_t timestamp = root["timestamp"].asInt64();
                        auto backup_time = std::chrono::system_clock::from_time_t(timestamp);
                        
                        if (backup_time > latest_time) {
                            latest_time = backup_time;
                            latest_backup_id = backup_id;
                        }
                    }
                }
            }
            
            return latest_backup_id;
            
        } catch (const std::exception& e) {
            return "";
        }
    }

    std::vector<std::string> filterChangedFiles(const std::string& base_backup_id,
                                               const std::vector<std::string>& all_files) {
        try {
            // Load base backup file metadata
            auto base_metadata = getBackupFileMetadata(base_backup_id);
            
            std::vector<std::string> changed_files;
            
            for (const std::string& file_path : all_files) {
                bool file_changed = true;
                
                // Check if file existed in base backup
                auto it = base_metadata.find(file_path);
                if (it != base_metadata.end()) {
                    const FileMetadata& base_file = it->second;
                    
                    // Check if file has changed
                    if (std::filesystem::exists(file_path)) {
                        auto current_modified_time = std::filesystem::last_write_time(file_path);
                        auto current_size = std::filesystem::file_size(file_path);
                        
                        // Convert file_time_type to system_clock::time_point
                        auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
                            current_modified_time - std::filesystem::file_time_type::clock::now() + 
                            std::chrono::system_clock::now());
                        
                        // Compare modification time and size
                        if (sctp == base_file.modified_time && current_size == base_file.size) {
                            // File appears unchanged, verify with checksum
                            std::string current_checksum = calculateFileChecksum(file_path);
                            if (current_checksum == base_file.checksum) {
                                file_changed = false;
                            }
                        }
                    }
                }
                
                if (file_changed) {
                    changed_files.push_back(file_path);
                }
            }
            
            return changed_files;
            
        } catch (const std::exception& e) {
            // On error, return all files (full backup)
            return all_files;
        }
    }

    bool recordBackup(const std::string& backup_id, const std::vector<std::string>& files) {
        try {
            Json::Value root;
            root["backup_id"] = backup_id;
            root["timestamp"] = std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch()).count();
            
            Json::Value files_array(Json::arrayValue);
            
            for (const std::string& file_path : files) {
                if (std::filesystem::exists(file_path)) {
                    Json::Value file_obj;
                    file_obj["path"] = file_path;
                    file_obj["size"] = static_cast<Json::UInt64>(std::filesystem::file_size(file_path));
                    
                    auto modified_time = std::filesystem::last_write_time(file_path);
                    auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
                        modified_time - std::filesystem::file_time_type::clock::now() + 
                        std::chrono::system_clock::now());
                    file_obj["modified_time"] = std::chrono::duration_cast<std::chrono::seconds>(
                        sctp.time_since_epoch()).count();
                    
                    file_obj["checksum"] = calculateFileChecksum(file_path);
                    
                    files_array.append(file_obj);
                }
            }
            
            root["files"] = files_array;
            
            std::string metadata_file = metadata_path_ + "/" + backup_id + ".json";
            std::ofstream file(metadata_file);
            file << root;
            
            return true;
            
        } catch (const std::exception& e) {
            return false;
        }
    }

    std::map<std::string, FileMetadata> getBackupFileMetadata(const std::string& backup_id) {
        std::map<std::string, FileMetadata> metadata;
        
        try {
            std::string metadata_file = metadata_path_ + "/" + backup_id + ".json";
            
            if (!std::filesystem::exists(metadata_file)) {
                return metadata;
            }
            
            Json::Value root;
            std::ifstream file(metadata_file);
            file >> root;
            
            const Json::Value& files_array = root["files"];
            for (const Json::Value& file_obj : files_array) {
                FileMetadata file_meta;
                file_meta.path = file_obj["path"].asString();
                file_meta.size = file_obj["size"].asUInt64();
                file_meta.modified_time = std::chrono::system_clock::from_time_t(
                    file_obj["modified_time"].asInt64());
                file_meta.checksum = file_obj["checksum"].asString();
                
                metadata[file_meta.path] = file_meta;
            }
            
        } catch (const std::exception& e) {
            // Return empty metadata on error
        }
        
        return metadata;
    }

private:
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
};

IncrementalBackup::IncrementalBackup() : pImpl(std::make_unique<Impl>()) {}

IncrementalBackup::~IncrementalBackup() = default;

bool IncrementalBackup::initialize(const std::string& backup_root_path) {
    return pImpl->initialize(backup_root_path);
}

void IncrementalBackup::shutdown() {
    pImpl->shutdown();
}

std::string IncrementalBackup::findLatestBackup() {
    return pImpl->findLatestBackup();
}

std::vector<std::string> IncrementalBackup::filterChangedFiles(const std::string& base_backup_id,
                                                             const std::vector<std::string>& all_files) {
    return pImpl->filterChangedFiles(base_backup_id, all_files);
}

bool IncrementalBackup::recordBackup(const std::string& backup_id, const std::vector<std::string>& files) {
    return pImpl->recordBackup(backup_id, files);
}

std::map<std::string, FileMetadata> IncrementalBackup::getBackupFileMetadata(const std::string& backup_id) {
    return pImpl->getBackupFileMetadata(backup_id);
}

} // namespace backup
} // namespace oaos