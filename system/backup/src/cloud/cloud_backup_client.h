#pragma once

#include "oaos/backup.h"
#include <memory>

namespace oaos {
namespace backup {

class CloudBackupClient {
public:
    CloudBackupClient();
    ~CloudBackupClient();

    bool initialize();
    void shutdown();

    bool uploadBackup(const std::string& backup_id,
                     const CloudBackupConfig& config,
                     ProgressCallback progress_cb = nullptr);

    bool downloadBackup(const std::string& backup_id,
                       const CloudBackupConfig& config,
                       ProgressCallback progress_cb = nullptr);

    std::vector<std::string> listBackups(const CloudBackupConfig& config);

    bool deleteCloudBackup(const std::string& backup_id,
                          const CloudBackupConfig& config);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

} // namespace backup
} // namespace oaos