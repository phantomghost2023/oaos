#include "dedup_engine.h"
#include <filesystem>
#include <fstream>
#include <json/json.h>
#include <map>
#include <unordered_set>

namespace oaos {
namespace backup {

class DedupEngine::Impl {
public:
    std::string dedup_store_path_;
    std::string index_file_path_;
    std::map<std::string, std::string> hash_to_path_; // hash -> file path in dedup store
    std::map<std::string, int> reference_count_; // hash -> reference count

    bool initialize(const std::string& dedup_store_path) {
        dedup_store_path_ = dedup_store_path;
        index_file_path_ = dedup_store_path_ + "/dedup_index.json";
        
        try {
            std::filesystem::create_directories(dedup_store_path_);
            loadIndex();
            return true;
        } catch (const std::exception& e) {
            return false;
        }
    }

    void shutdown() {
        saveIndex();
    }

    bool hasFile(const std::string& file_hash) {
        return hash_to_path_.find(file_hash) != hash_to_path_.end();
    }

    bool addFile(const std::string& file_hash, const std::string& file_path) {
        try {
            if (hasFile(file_hash)) {
                // File already exists, just increment reference count
                reference_count_[file_hash]++;
                saveIndex();
                return true;
            }
            
            // Copy file to dedup store
            std::string dedup_file_path = dedup_store_path_ + "/" + file_hash;
            std::filesystem::copy_file(file_path, dedup_file_path);
            
            // Update index
            hash_to_path_[file_hash] = dedup_file_path;
            reference_count_[file_hash] = 1;
            
            saveIndex();
            return true;
            
        } catch (const std::exception& e) {
            return false;
        }
    }

    bool linkFile(const std::string& file_hash, const std::string& target_path) {
        try {
            auto it = hash_to_path_.find(file_hash);
            if (it == hash_to_path_.end()) {
                return false;
            }
            
            const std::string& source_path = it->second;
            
            // Create hard link
            std::filesystem::create_hard_link(source_path, target_path);
            
            // Increment reference count
            reference_count_[file_hash]++;
            saveIndex();
            
            return true;
            
        } catch (const std::exception& e) {
            // Fall back to copy if hard link fails
            try {
                auto it = hash_to_path_.find(file_hash);
                if (it != hash_to_path_.end()) {
                    std::filesystem::copy_file(it->second, target_path);
                    reference_count_[file_hash]++;
                    saveIndex();
                    return true;
                }
            } catch (const std::exception& e2) {
                // Both hard link and copy failed
            }
            return false;
        }
    }

    uint64_t getTotalFiles() {
        return hash_to_path_.size();
    }

    uint64_t getTotalSize() {
        uint64_t total_size = 0;
        
        try {
            for (const auto& pair : hash_to_path_) {
                if (std::filesystem::exists(pair.second)) {
                    total_size += std::filesystem::file_size(pair.second);
                }
            }
        } catch (const std::exception& e) {
            // Return partial size on error
        }
        
        return total_size;
    }

    uint64_t getSavedSpace() {
        uint64_t saved_space = 0;
        
        try {
            for (const auto& pair : hash_to_path_) {
                const std::string& hash = pair.first;
                const std::string& file_path = pair.second;
                
                if (std::filesystem::exists(file_path)) {
                    uint64_t file_size = std::filesystem::file_size(file_path);
                    int ref_count = reference_count_.at(hash);
                    
                    if (ref_count > 1) {
                        saved_space += file_size * (ref_count - 1);
                    }
                }
            }
        } catch (const std::exception& e) {
            // Return partial saved space on error
        }
        
        return saved_space;
    }

    bool cleanupUnusedFiles() {
        try {
            std::vector<std::string> files_to_remove;
            
            for (const auto& pair : hash_to_path_) {
                const std::string& hash = pair.first;
                const std::string& file_path = pair.second;
                
                if (reference_count_[hash] <= 0) {
                    files_to_remove.push_back(hash);
                    
                    if (std::filesystem::exists(file_path)) {
                        std::filesystem::remove(file_path);
                    }
                }
            }
            
            // Remove from index
            for (const std::string& hash : files_to_remove) {
                hash_to_path_.erase(hash);
                reference_count_.erase(hash);
            }
            
            saveIndex();
            return true;
            
        } catch (const std::exception& e) {
            return false;
        }
    }

private:
    void loadIndex() {
        try {
            if (!std::filesystem::exists(index_file_path_)) {
                return; // No index file yet, start with empty index
            }
            
            std::ifstream file(index_file_path_);
            Json::Value root;
            file >> root;
            
            const Json::Value& files = root["files"];
            for (const Json::Value& file_obj : files) {
                std::string hash = file_obj["hash"].asString();
                std::string path = file_obj["path"].asString();
                int ref_count = file_obj["reference_count"].asInt();
                
                hash_to_path_[hash] = path;
                reference_count_[hash] = ref_count;
            }
            
        } catch (const std::exception& e) {
            // Start with empty index on error
            hash_to_path_.clear();
            reference_count_.clear();
        }
    }

    void saveIndex() {
        try {
            Json::Value root;
            Json::Value files_array(Json::arrayValue);
            
            for (const auto& pair : hash_to_path_) {
                const std::string& hash = pair.first;
                const std::string& path = pair.second;
                
                Json::Value file_obj;
                file_obj["hash"] = hash;
                file_obj["path"] = path;
                file_obj["reference_count"] = reference_count_[hash];
                
                files_array.append(file_obj);
            }
            
            root["files"] = files_array;
            
            std::ofstream file(index_file_path_);
            file << root;
            
        } catch (const std::exception& e) {
            // Ignore save errors for now
        }
    }
};

DedupEngine::DedupEngine() : pImpl(std::make_unique<Impl>()) {}

DedupEngine::~DedupEngine() = default;

bool DedupEngine::initialize(const std::string& dedup_store_path) {
    return pImpl->initialize(dedup_store_path);
}

void DedupEngine::shutdown() {
    pImpl->shutdown();
}

bool DedupEngine::hasFile(const std::string& file_hash) {
    return pImpl->hasFile(file_hash);
}

bool DedupEngine::addFile(const std::string& file_hash, const std::string& file_path) {
    return pImpl->addFile(file_hash, file_path);
}

bool DedupEngine::linkFile(const std::string& file_hash, const std::string& target_path) {
    return pImpl->linkFile(file_hash, target_path);
}

uint64_t DedupEngine::getTotalFiles() {
    return pImpl->getTotalFiles();
}

uint64_t DedupEngine::getTotalSize() {
    return pImpl->getTotalSize();
}

uint64_t DedupEngine::getSavedSpace() {
    return pImpl->getSavedSpace();
}

bool DedupEngine::cleanupUnusedFiles() {
    return pImpl->cleanupUnusedFiles();
}

} // namespace backup
} // namespace oaos