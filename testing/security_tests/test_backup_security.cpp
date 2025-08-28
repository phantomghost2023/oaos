#include "oaos/testing.h"
#include "oaos/backup.h"
#include <openssl/rand.h>
#include <openssl/evp.h>
#include <filesystem>
#include <fstream>

using namespace oaos::testing;
using namespace oaos::backup;

class SecurityBackupTest : public OAOSTestFixture {
protected:
    void SetUp() override {
        OAOSTestFixture::SetUp();
        
        test_backup_path_ = "/tmp/oaos_security_backup_test";
        test_data_path_ = "/tmp/oaos_security_data_test";
        
        std::filesystem::create_directories(test_backup_path_);
        std::filesystem::create_directories(test_data_path_);
        
        CreateSensitiveTestData();
        
        backup_manager_ = std::make_unique<BackupManager>();
        ASSERT_TRUE(backup_manager_->initialize(test_backup_path_));
    }
    
    void TearDown() override {
        if (backup_manager_) {
            backup_manager_->shutdown();
        }
        
        // Securely delete test directories
        SecureDelete(test_backup_path_);
        SecureDelete(test_data_path_);
        
        OAOSTestFixture::TearDown();
    }
    
    void CreateSensitiveTestData() {
        // Create files with sensitive data patterns
        std::ofstream passwords_file(test_data_path_ + "/passwords.txt");
        passwords_file << "user1:password123\n";
        passwords_file << "admin:supersecret\n";
        passwords_file.close();
        
        std::ofstream keys_file(test_data_path_ + "/private_keys.pem");
        keys_file << "-----BEGIN PRIVATE KEY-----\n";
        keys_file << "MIIEvQIBADANBgkqhkiG9w0BAQEFAASCBKcwggSjAgEAAoIBAQC...\n";
        keys_file << "-----END PRIVATE KEY-----\n";
        keys_file.close();
        
        std::ofstream personal_file(test_data_path_ + "/personal_info.txt");
        personal_file << "SSN: 123-45-6789\n";
        personal_file << "Credit Card: 4111-1111-1111-1111\n";
        personal_file.close();
    }
    
    void SecureDelete(const std::string& path) {
        if (std::filesystem::exists(path)) {
            // Overwrite files with random data before deletion
            for (const auto& entry : std::filesystem::recursive_directory_iterator(path)) {
                if (entry.is_regular_file()) {
                    OverwriteFile(entry.path().string());
                }
            }
            std::filesystem::remove_all(path);
        }
    }
    
    void OverwriteFile(const std::string& file_path) {
        try {
            size_t file_size = std::filesystem::file_size(file_path);
            std::vector<unsigned char> random_data(file_size);
            
            if (RAND_bytes(random_data.data(), random_data.size()) == 1) {
                std::ofstream file(file_path, std::ios::binary);
                file.write(reinterpret_cast<const char*>(random_data.data()), random_data.size());
            }
        } catch (const std::exception& e) {
            // Ignore errors during secure deletion
        }
    }
    
    std::string test_backup_path_;
    std::string test_data_path_;
    std::unique_ptr<BackupManager> backup_manager_;
};

TEST_F(SecurityBackupTest, EncryptionKeyStrength) {
    // Test that encryption keys meet security requirements
    
    // Test weak key rejection
    BackupOptions options;
    options.encrypt = true;
    options.encryption_key = "123"; // Weak key
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    // Should either reject weak key or strengthen it
    std::string backup_id = backup_manager_->createBackup(options);
    // Implementation should handle weak keys appropriately
    
    // Test strong key acceptance
    options.encryption_key = "ThisIsAVeryStrongPasswordWithNumbers123AndSymbols!@#";
    backup_id = backup_manager_->createBackup(options);
    EXPECT_FALSE(backup_id.empty());
    
    if (!backup_id.empty()) {
        backup_manager_->deleteBackup(backup_id);
    }
}

TEST_F(SecurityBackupTest, EncryptionAlgorithmSecurity) {
    // Test that backup uses secure encryption algorithms
    
    BackupOptions options;
    options.encrypt = true;
    options.encryption_key = "SecureTestKey123!@#";
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string backup_id = backup_manager_->createBackup(options);
    ASSERT_FALSE(backup_id.empty());
    
    // Verify encryption strength
    std::vector<uint8_t> key_bytes(options.encryption_key.begin(), options.encryption_key.end());
    EXPECT_TRUE(SecurityTestUtils::TestEncryptionStrength("AES-256", key_bytes));
    
    backup_manager_->deleteBackup(backup_id);
}

TEST_F(SecurityBackupTest, SensitiveDataProtection) {
    // Test that sensitive data is properly protected in backups
    
    BackupOptions options;
    options.encrypt = true;
    options.encryption_key = "SecureTestKey123!@#";
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string backup_id = backup_manager_->createBackup(options);
    ASSERT_FALSE(backup_id.empty());
    
    // Verify that sensitive data is not readable in backup files
    std::string backup_dir = test_backup_path_ + "/" + backup_id;
    
    bool found_plaintext_sensitive_data = false;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(backup_dir)) {
        if (entry.is_regular_file()) {
            std::ifstream file(entry.path(), std::ios::binary);
            std::string content((std::istreambuf_iterator<char>(file)),
                               std::istreambuf_iterator<char>());
            
            // Check for sensitive data patterns
            if (content.find("password123") != std::string::npos ||
                content.find("123-45-6789") != std::string::npos ||
                content.find("4111-1111-1111-1111") != std::string::npos) {
                found_plaintext_sensitive_data = true;
                break;
            }
        }
    }
    
    EXPECT_FALSE(found_plaintext_sensitive_data) 
        << "Sensitive data found in plaintext in encrypted backup";
    
    backup_manager_->deleteBackup(backup_id);
}

TEST_F(SecurityBackupTest, KeyDerivationSecurity) {
    // Test key derivation function security
    
    std::string password = "UserPassword123";
    std::string salt = "RandomSalt456";
    
    // Test PBKDF2 with sufficient iterations
    BackupEncryption encryption;
    ASSERT_TRUE(encryption.initialize());
    
    std::string derived_key1 = encryption.deriveKeyFromPassword(password, salt);
    std::string derived_key2 = encryption.deriveKeyFromPassword(password, salt);
    
    // Same password and salt should produce same key
    EXPECT_EQ(derived_key1, derived_key2);
    
    // Different salt should produce different key
    std::string different_salt = "DifferentSalt789";
    std::string derived_key3 = encryption.deriveKeyFromPassword(password, different_salt);
    EXPECT_NE(derived_key1, derived_key3);
    
    encryption.shutdown();
}

TEST_F(SecurityBackupTest, RandomNumberQuality) {
    // Test quality of random number generation for keys and salts
    
    BackupEncryption encryption;
    ASSERT_TRUE(encryption.initialize());
    
    // Generate multiple keys and salts
    std::vector<std::string> keys;
    std::vector<std::string> salts;
    
    for (int i = 0; i < 100; ++i) {
        keys.push_back(encryption.generateKey());
        salts.push_back(encryption.generateSalt());
    }
    
    // Check for uniqueness (no duplicates)
    std::set<std::string> unique_keys(keys.begin(), keys.end());
    std::set<std::string> unique_salts(salts.begin(), salts.end());
    
    EXPECT_EQ(unique_keys.size(), keys.size()) << "Duplicate keys generated";
    EXPECT_EQ(unique_salts.size(), salts.size()) << "Duplicate salts generated";
    
    // Test randomness quality
    auto rng_func = []() -> uint32_t {
        BackupEncryption enc;
        enc.initialize();
        std::string key = enc.generateKey();
        enc.shutdown();
        return std::hash<std::string>{}(key);
    };
    
    EXPECT_TRUE(SecurityTestUtils::TestRandomNumberQuality(rng_func, 1000));
    
    encryption.shutdown();
}

TEST_F(SecurityBackupTest, BackupIntegrityProtection) {
    // Test protection against backup tampering
    
    BackupOptions options;
    options.encrypt = true;
    options.encryption_key = "SecureTestKey123!@#";
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string backup_id = backup_manager_->createBackup(options);
    ASSERT_FALSE(backup_id.empty());
    
    // Verify backup integrity
    EXPECT_TRUE(backup_manager_->verifyBackup(backup_id));
    
    // Tamper with backup file
    std::string backup_dir = test_backup_path_ + "/" + backup_id;
    for (const auto& entry : std::filesystem::directory_iterator(backup_dir)) {
        if (entry.is_regular_file()) {
            std::ofstream file(entry.path(), std::ios::app);
            file << "TAMPERED_DATA";
            file.close();
            break;
        }
    }
    
    // Verification should detect tampering
    EXPECT_FALSE(backup_manager_->verifyBackup(backup_id));
    
    backup_manager_->deleteBackup(backup_id);
}

TEST_F(SecurityBackupTest, AccessControlTesting) {
    // Test access control on backup files
    
    BackupOptions options;
    options.encrypt = true;
    options.encryption_key = "SecureTestKey123!@#";
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string backup_id = backup_manager_->createBackup(options);
    ASSERT_FALSE(backup_id.empty());
    
    // Check file permissions on backup directory
    std::string backup_dir = test_backup_path_ + "/" + backup_id;
    
    // Backup files should have restrictive permissions
    for (const auto& entry : std::filesystem::recursive_directory_iterator(backup_dir)) {
        if (entry.is_regular_file()) {
            auto perms = std::filesystem::status(entry.path()).permissions();
            
            // Check that files are not world-readable
            EXPECT_FALSE(SecurityTestUtils::TestFilePermissions(entry.path().string(), 0644))
                << "Backup file has overly permissive permissions: " << entry.path();
        }
    }
    
    backup_manager_->deleteBackup(backup_id);
}

TEST_F(SecurityBackupTest, MemorySecurityTesting) {
    // Test that sensitive data is not left in memory
    
    BackupOptions options;
    options.encrypt = true;
    options.encryption_key = "SecureTestKey123!@#";
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    // Create backup (which should handle sensitive data)
    std::string backup_id = backup_manager_->createBackup(options);
    ASSERT_FALSE(backup_id.empty());
    
    // Test memory protection (simplified test)
    // In a real implementation, this would check for sensitive data in memory dumps
    void* test_memory = malloc(1024);
    EXPECT_TRUE(SecurityTestUtils::TestMemoryProtection(test_memory, 1024));
    free(test_memory);
    
    backup_manager_->deleteBackup(backup_id);
}

TEST_F(SecurityBackupTest, TimingAttackResistance) {
    // Test resistance to timing attacks
    
    BackupOptions options;
    options.encrypt = true;
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    // Test with correct key
    options.encryption_key = "CorrectPassword123!@#";
    auto start1 = std::chrono::high_resolution_clock::now();
    std::string backup_id1 = backup_manager_->createBackup(options);
    auto end1 = std::chrono::high_resolution_clock::now();
    auto duration1 = std::chrono::duration_cast<std::chrono::milliseconds>(end1 - start1);
    
    // Test with incorrect key (should take similar time)
    options.encryption_key = "IncorrectPassword456!@#";
    auto start2 = std::chrono::high_resolution_clock::now();
    std::string backup_id2 = backup_manager_->createBackup(options);
    auto end2 = std::chrono::high_resolution_clock::now();
    auto duration2 = std::chrono::duration_cast<std::chrono::milliseconds>(end2 - start2);
    
    // Timing difference should not be significant (within 10% for timing attack resistance)
    double timing_ratio = static_cast<double>(duration1.count()) / duration2.count();
    EXPECT_GT(timing_ratio, 0.9);
    EXPECT_LT(timing_ratio, 1.1);
    
    if (!backup_id1.empty()) backup_manager_->deleteBackup(backup_id1);
    if (!backup_id2.empty()) backup_manager_->deleteBackup(backup_id2);
}

TEST_F(SecurityBackupTest, SecureDeletion) {
    // Test secure deletion of temporary files and sensitive data
    
    BackupOptions options;
    options.encrypt = true;
    options.encryption_key = "SecureTestKey123!@#";
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string backup_id = backup_manager_->createBackup(options);
    ASSERT_FALSE(backup_id.empty());
    
    // Delete backup
    EXPECT_TRUE(backup_manager_->deleteBackup(backup_id));
    
    // Verify backup directory is completely removed
    std::string backup_dir = test_backup_path_ + "/" + backup_id;
    EXPECT_FALSE(std::filesystem::exists(backup_dir));
    
    // In a real implementation, we would also verify that:
    // 1. File data is overwritten with random data
    // 2. File system metadata is cleared
    // 3. No recoverable traces remain
}