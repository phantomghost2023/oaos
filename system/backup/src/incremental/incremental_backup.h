#pragma once

#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <memory>

namespace oaos {
namespace backup {

struct FileMetadata {
    std::string path;
    uint64_t size;
    std::chrono::system_clock::time_point modified_time;
    std::string checksum;
};

class IncrementalBackup {
public:
    IncrementalBackup();
    ~IncrementalBackup();

    bool initialize(const std::string& backup_root_path);
    void shutdown();

    // Find the latest backup to use as base for incremental
    std::string findLatestBackup();
    
    // Filter files that have changed since the last backup
    std::vector<std::string> filterChangedFiles(const std::string& base_backup_id,
                                               const std::vector<std::string>& all_files);
    
    // Record backup metadata for future incremental backups
    bool recordBackup(const std::string& backup_id, const std::vector<std::string>& files);
    
    // Get file metadata from previous backup
    std::map<std::string, FileMetadata> getBackupFileMetadata(const std::string& backup_id);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

} // namespace backup
} // namespace oaos