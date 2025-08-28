#pragma once

#include <string>
#include <memory>

namespace oaos {
namespace backup {

class DedupEngine {
public:
    DedupEngine();
    ~DedupEngine();

    bool initialize(const std::string& dedup_store_path);
    void shutdown();

    // Check if file with given hash already exists in dedup store
    bool hasFile(const std::string& file_hash);
    
    // Add file to dedup store
    bool addFile(const std::string& file_hash, const std::string& file_path);
    
    // Create hard link to existing file in dedup store
    bool linkFile(const std::string& file_hash, const std::string& target_path);
    
    // Get statistics
    uint64_t getTotalFiles();
    uint64_t getTotalSize();
    uint64_t getSavedSpace();
    
    // Cleanup unused files
    bool cleanupUnusedFiles();

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

} // namespace backup
} // namespace oaos