#include "backup_encryption.h"
#include <openssl/evp.h>
#include <openssl/aes.h>
#include <openssl/rand.h>
#include <openssl/sha.h>
#include <openssl/pbkdf2.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include <random>
#include <iomanip>
#include <sstream>

namespace oaos {
namespace backup {

class BackupEncryption::Impl {
public:
    static constexpr int AES_KEY_SIZE = 32; // 256-bit
    static constexpr int AES_IV_SIZE = 16;  // 128-bit
    static constexpr int SALT_SIZE = 32;
    static constexpr int PBKDF2_ITERATIONS = 100000;

    bool initialize() {
        // Initialize OpenSSL
        OpenSSL_add_all_algorithms();
        return true;
    }

    void shutdown() {
        EVP_cleanup();
    }

    bool encryptBackup(const std::string& backup_path, const std::string& key) {
        try {
            // Create encrypted directory
            std::string encrypted_path = backup_path + ".encrypted";
            std::filesystem::create_directories(encrypted_path);
            
            // Encrypt all files in backup directory
            for (const auto& entry : std::filesystem::recursive_directory_iterator(backup_path)) {
                if (entry.is_regular_file()) {
                    std::string relative_path = std::filesystem::relative(entry.path(), backup_path);
                    std::string encrypted_file_path = encrypted_path + "/" + relative_path + ".enc";
                    
                    // Create directory structure
                    std::filesystem::create_directories(
                        std::filesystem::path(encrypted_file_path).parent_path());
                    
                    if (!encryptFile(entry.path().string(), encrypted_file_path, key)) {
                        return false;
                    }
                }
            }
            
            // Remove original backup directory
            std::filesystem::remove_all(backup_path);
            
            // Rename encrypted directory
            std::filesystem::rename(encrypted_path, backup_path);
            
            return true;
            
        } catch (const std::exception& e) {
            return false;
        }
    }

    bool decryptBackup(const std::string& backup_path, const std::string& key) {
        try {
            // Create decrypted directory
            std::string decrypted_path = backup_path + ".decrypted";
            std::filesystem::create_directories(decrypted_path);
            
            // Decrypt all files in backup directory
            for (const auto& entry : std::filesystem::recursive_directory_iterator(backup_path)) {
                if (entry.is_regular_file() && entry.path().extension() == ".enc") {
                    std::string relative_path = std::filesystem::relative(entry.path(), backup_path);
                    
                    // Remove .enc extension
                    std::string relative_path_str = relative_path.string();
                    if (relative_path_str.size() > 4) {
                        relative_path_str = relative_path_str.substr(0, relative_path_str.size() - 4);
                    }
                    
                    std::string decrypted_file_path = decrypted_path + "/" + relative_path_str;
                    
                    // Create directory structure
                    std::filesystem::create_directories(
                        std::filesystem::path(decrypted_file_path).parent_path());
                    
                    if (!decryptFile(entry.path().string(), decrypted_file_path, key)) {
                        return false;
                    }
                }
            }
            
            // Remove encrypted backup directory
            std::filesystem::remove_all(backup_path);
            
            // Rename decrypted directory
            std::filesystem::rename(decrypted_path, backup_path);
            
            return true;
            
        } catch (const std::exception& e) {
            return false;
        }
    }

    bool encryptFile(const std::string& input_path, 
                    const std::string& output_path, 
                    const std::string& key) {
        try {
            std::ifstream input(input_path, std::ios::binary);
            std::ofstream output(output_path, std::ios::binary);
            
            if (!input.is_open() || !output.is_open()) {
                return false;
            }
            
            // Generate random IV
            unsigned char iv[AES_IV_SIZE];
            if (RAND_bytes(iv, AES_IV_SIZE) != 1) {
                return false;
            }
            
            // Write IV to output file
            output.write(reinterpret_cast<const char*>(iv), AES_IV_SIZE);
            
            // Derive key from password
            unsigned char derived_key[AES_KEY_SIZE];
            if (!deriveKey(key, iv, derived_key)) {
                return false;
            }
            
            // Initialize encryption context
            EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
            if (!ctx) {
                return false;
            }
            
            if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), nullptr, derived_key, iv) != 1) {
                EVP_CIPHER_CTX_free(ctx);
                return false;
            }
            
            // Encrypt file in chunks
            const int BUFFER_SIZE = 4096;
            unsigned char input_buffer[BUFFER_SIZE];
            unsigned char output_buffer[BUFFER_SIZE + AES_BLOCK_SIZE];
            int output_len;
            
            while (input.read(reinterpret_cast<char*>(input_buffer), BUFFER_SIZE) || input.gcount() > 0) {
                int bytes_read = input.gcount();
                
                if (EVP_EncryptUpdate(ctx, output_buffer, &output_len, input_buffer, bytes_read) != 1) {
                    EVP_CIPHER_CTX_free(ctx);
                    return false;
                }
                
                output.write(reinterpret_cast<const char*>(output_buffer), output_len);
            }
            
            // Finalize encryption
            if (EVP_EncryptFinal_ex(ctx, output_buffer, &output_len) != 1) {
                EVP_CIPHER_CTX_free(ctx);
                return false;
            }
            
            output.write(reinterpret_cast<const char*>(output_buffer), output_len);
            
            EVP_CIPHER_CTX_free(ctx);
            return true;
            
        } catch (const std::exception& e) {
            return false;
        }
    }

    bool decryptFile(const std::string& input_path, 
                    const std::string& output_path, 
                    const std::string& key) {
        try {
            std::ifstream input(input_path, std::ios::binary);
            std::ofstream output(output_path, std::ios::binary);
            
            if (!input.is_open() || !output.is_open()) {
                return false;
            }
            
            // Read IV from input file
            unsigned char iv[AES_IV_SIZE];
            input.read(reinterpret_cast<char*>(iv), AES_IV_SIZE);
            
            if (input.gcount() != AES_IV_SIZE) {
                return false;
            }
            
            // Derive key from password
            unsigned char derived_key[AES_KEY_SIZE];
            if (!deriveKey(key, iv, derived_key)) {
                return false;
            }
            
            // Initialize decryption context
            EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
            if (!ctx) {
                return false;
            }
            
            if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), nullptr, derived_key, iv) != 1) {
                EVP_CIPHER_CTX_free(ctx);
                return false;
            }
            
            // Decrypt file in chunks
            const int BUFFER_SIZE = 4096;
            unsigned char input_buffer[BUFFER_SIZE];
            unsigned char output_buffer[BUFFER_SIZE + AES_BLOCK_SIZE];
            int output_len;
            
            while (input.read(reinterpret_cast<char*>(input_buffer), BUFFER_SIZE) || input.gcount() > 0) {
                int bytes_read = input.gcount();
                
                if (EVP_DecryptUpdate(ctx, output_buffer, &output_len, input_buffer, bytes_read) != 1) {
                    EVP_CIPHER_CTX_free(ctx);
                    return false;
                }
                
                output.write(reinterpret_cast<const char*>(output_buffer), output_len);
            }
            
            // Finalize decryption
            if (EVP_DecryptFinal_ex(ctx, output_buffer, &output_len) != 1) {
                EVP_CIPHER_CTX_free(ctx);
                return false;
            }
            
            output.write(reinterpret_cast<const char*>(output_buffer), output_len);
            
            EVP_CIPHER_CTX_free(ctx);
            return true;
            
        } catch (const std::exception& e) {
            return false;
        }
    }

    std::string generateKey() {
        unsigned char key[AES_KEY_SIZE];
        if (RAND_bytes(key, AES_KEY_SIZE) != 1) {
            return "";
        }
        
        return bytesToHex(key, AES_KEY_SIZE);
    }

    std::string deriveKeyFromPassword(const std::string& password, const std::string& salt) {
        unsigned char derived_key[AES_KEY_SIZE];
        std::vector<unsigned char> salt_bytes = hexToBytes(salt);
        
        if (PKCS5_PBKDF2_HMAC(password.c_str(), password.length(),
                             salt_bytes.data(), salt_bytes.size(),
                             PBKDF2_ITERATIONS, EVP_sha256(),
                             AES_KEY_SIZE, derived_key) != 1) {
            return "";
        }
        
        return bytesToHex(derived_key, AES_KEY_SIZE);
    }

    std::string generateSalt() {
        unsigned char salt[SALT_SIZE];
        if (RAND_bytes(salt, SALT_SIZE) != 1) {
            return "";
        }
        
        return bytesToHex(salt, SALT_SIZE);
    }

    bool verifyEncryption(const std::string& encrypted_path, const std::string& key) {
        // TODO: Implement encryption verification
        return std::filesystem::exists(encrypted_path);
    }

private:
    bool deriveKey(const std::string& password, const unsigned char* salt, unsigned char* derived_key) {
        return PKCS5_PBKDF2_HMAC(password.c_str(), password.length(),
                                salt, AES_IV_SIZE,
                                PBKDF2_ITERATIONS, EVP_sha256(),
                                AES_KEY_SIZE, derived_key) == 1;
    }

    std::string bytesToHex(const unsigned char* bytes, int length) {
        std::stringstream ss;
        ss << std::hex << std::setfill('0');
        for (int i = 0; i < length; ++i) {
            ss << std::setw(2) << static_cast<unsigned int>(bytes[i]);
        }
        return ss.str();
    }

    std::vector<unsigned char> hexToBytes(const std::string& hex) {
        std::vector<unsigned char> bytes;
        for (size_t i = 0; i < hex.length(); i += 2) {
            std::string byte_string = hex.substr(i, 2);
            unsigned char byte = static_cast<unsigned char>(std::strtol(byte_string.c_str(), nullptr, 16));
            bytes.push_back(byte);
        }
        return bytes;
    }
};

BackupEncryption::BackupEncryption() : pImpl(std::make_unique<Impl>()) {}

BackupEncryption::~BackupEncryption() = default;

bool BackupEncryption::initialize() {
    return pImpl->initialize();
}

void BackupEncryption::shutdown() {
    pImpl->shutdown();
}

bool BackupEncryption::encryptBackup(const std::string& backup_path, const std::string& key) {
    return pImpl->encryptBackup(backup_path, key);
}

bool BackupEncryption::decryptBackup(const std::string& backup_path, const std::string& key) {
    return pImpl->decryptBackup(backup_path, key);
}

bool BackupEncryption::encryptFile(const std::string& input_path, 
                                  const std::string& output_path, 
                                  const std::string& key) {
    return pImpl->encryptFile(input_path, output_path, key);
}

bool BackupEncryption::decryptFile(const std::string& input_path, 
                                  const std::string& output_path, 
                                  const std::string& key) {
    return pImpl->decryptFile(input_path, output_path, key);
}

std::string BackupEncryption::generateKey() {
    return pImpl->generateKey();
}

std::string BackupEncryption::deriveKeyFromPassword(const std::string& password, const std::string& salt) {
    return pImpl->deriveKeyFromPassword(password, salt);
}

std::string BackupEncryption::generateSalt() {
    return pImpl->generateSalt();
}

bool BackupEncryption::verifyEncryption(const std::string& encrypted_path, const std::string& key) {
    return pImpl->verifyEncryption(encrypted_path, key);
}

} // namespace backup
} // namespace oaos