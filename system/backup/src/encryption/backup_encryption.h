#pragma once

#include <string>
#include <vector>
#include <memory>

namespace oaos {
namespace backup {

class BackupEncryption {
public:
    BackupEncryption();
    ~BackupEncryption();

    bool initialize();
    void shutdown();

    // Encrypt entire backup directory
    bool encryptBackup(const std::string& backup_path, const std::string& key);
    
    // Decrypt entire backup directory
    bool decryptBackup(const std::string& backup_path, const std::string& key);
    
    // Encrypt single file
    bool encryptFile(const std::string& input_path, 
                    const std::string& output_path, 
                    const std::string& key);
    
    // Decrypt single file
    bool decryptFile(const std::string& input_path, 
                    const std::string& output_path, 
                    const std::string& key);
    
    // Key management
    std::string generateKey();
    std::string deriveKeyFromPassword(const std::string& password, const std::string& salt);
    std::string generateSalt();
    
    // Verification
    bool verifyEncryption(const std::string& encrypted_path, const std::string& key);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

} // namespace backup
} // namespace oaos