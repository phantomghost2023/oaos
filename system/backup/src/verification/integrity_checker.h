#pragma once

#include "oaos/backup.h"
#include <memory>

namespace oaos {
namespace backup {

class IntegrityChecker {
public:
    IntegrityChecker();
    ~IntegrityChecker();

    bool initialize();
    void shutdown();

    bool verifyBackup(const std::string& backup_id, 
                     const BackupMetadata& metadata,
                     LogCallback log_cb = nullptr);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

} // namespace backup
} // namespace oaos