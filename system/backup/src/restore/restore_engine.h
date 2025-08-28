#pragma once

#include "oaos/backup.h"
#include <memory>

namespace oaos {
namespace backup {

class RestoreEngine {
public:
    RestoreEngine();
    ~RestoreEngine();

    bool initialize(const std::string& backup_root_path);
    void shutdown();

    bool restoreBackup(const std::string& backup_id,
                      const BackupMetadata& metadata,
                      const RestoreOptions& options,
                      ProgressCallback progress_cb,
                      LogCallback log_cb);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

} // namespace backup
} // namespace oaos