#include "oaos/testing.h"
#include "oaos/backup.h"
#include <filesystem>
#include <fstream>

using namespace oaos::testing;
using namespace oaos::backup;

class UnitBackupSystemTest : public OAOSTestFixture {
protected:
    void SetUp() override {
        OAOSTestFixture::SetUp();
        
        // Create test backup directory
        test_backup_path_ = "/tmp/oaos_tests/backup_unit_tests";
        std::filesystem::create_directories(test_backup_path_);
        
        // Create test data
        test_data_path_ = "/tmp/oaos_tests/backup_test_data";
        std::filesystem::create_directories(test_data_path_);
        CreateTestData();
        
        // Initialize backup manager
        backup_manager_ = std::make_unique<BackupManager>();
        ASSERT_TRUE(backup_manager_->initialize(test_backup_path_));
    }
    
    void TearDown() override {
        if (backup_manager_) {
            backup_manager_->shutdown();
        }
        
        // Clean up test directories
        std::filesystem::remove_all(test_backup_path_);
        std::filesystem::remove_all(test_data_path_);
        
        OAOSTestFixture::TearDown();
    }
    
    void CreateTestData() {
        // Create test files
        std::ofstream file1(test_data_path_ + "/test1.txt");
        file1 << "Test file 1 content\n";
        file1.close();
        
        std::ofstream file2(test_data_path_ + "/test2.txt");
        file2 << "Test file 2 content\n";
        file2.close();
        
        // Create subdirectory with file
        std::filesystem::create_directories(test_data_path_ + "/subdir");
        std::ofstream file3(test_data_path_ + "/subdir/test3.txt");
        file3 << "Test file 3 content in subdirectory\n";
        file3.close();
    }
    
    std::string test_backup_path_;
    std::string test_data_path_;
    std::unique_ptr<BackupManager> backup_manager_;
};

TEST_F(UnitBackupSystemTest, BackupManagerInitialization) {
    // Test that backup manager initializes correctly
    BackupManager manager;
    EXPECT_TRUE(manager.initialize("/tmp/test_backup_init"));
    manager.shutdown();
    
    // Clean up
    std::filesystem::remove_all("/tmp/test_backup_init");
}

TEST_F(UnitBackupSystemTest, BasicBackupCreation) {
    BackupOptions options;
    options.encrypt = false;
    options.incremental = false;
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string backup_id = backup_manager_->createBackup(options);
    EXPECT_FALSE(backup_id.empty());
    
    // Verify backup was created
    auto backups = backup_manager_->listBackups();
    EXPECT_EQ(backups.size(), 1);
    EXPECT_EQ(backups[0].backup_id, backup_id);
    EXPECT_FALSE(backups[0].encrypted);
    EXPECT_FALSE(backups[0].incremental);
}

TEST_F(UnitBackupSystemTest, EncryptedBackupCreation) {
    BackupOptions options;
    options.encrypt = true;
    options.encryption_key = "test_key_123";
    options.incremental = false;
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string backup_id = backup_manager_->createBackup(options);
    EXPECT_FALSE(backup_id.empty());
    
    // Verify backup metadata
    auto metadata = backup_manager_->getBackupMetadata(backup_id);
    EXPECT_TRUE(metadata.encrypted);
    EXPECT_EQ(metadata.backup_id, backup_id);
}

TEST_F(UnitBackupSystemTest, IncrementalBackupCreation) {
    // Create first backup
    BackupOptions options;
    options.encrypt = false;
    options.incremental = true;
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string backup_id1 = backup_manager_->createBackup(options);
    EXPECT_FALSE(backup_id1.empty());
    
    // Modify a file
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    std::ofstream modified_file(test_data_path_ + "/test1.txt", std::ios::app);
    modified_file << "Additional content for incremental test\n";
    modified_file.close();
    
    // Create incremental backup
    std::string backup_id2 = backup_manager_->createBackup(options);
    EXPECT_FALSE(backup_id2.empty());
    EXPECT_NE(backup_id1, backup_id2);
    
    // Verify incremental backup metadata
    auto metadata2 = backup_manager_->getBackupMetadata(backup_id2);
    EXPECT_TRUE(metadata2.incremental);
    EXPECT_EQ(metadata2.parent_backup_id, backup_id1);
}

TEST_F(UnitBackupSystemTest, BackupVerification) {
    // Create a backup
    BackupOptions options;
    options.encrypt = false;
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string backup_id = backup_manager_->createBackup(options);
    EXPECT_FALSE(backup_id.empty());
    
    // Verify backup integrity
    bool verified = backup_manager_->verifyBackup(backup_id);
    EXPECT_TRUE(verified);
}

TEST_F(UnitBackupSystemTest, BackupRestore) {
    // Create a backup
    BackupOptions options;
    options.encrypt = false;
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string backup_id = backup_manager_->createBackup(options);
    EXPECT_FALSE(backup_id.empty());
    
    // Create restore target directory
    std::string restore_path = "/tmp/oaos_tests/restore_test";
    std::filesystem::create_directories(restore_path);
    
    RestoreOptions restore_options;
    restore_options.target_path = restore_path;
    restore_options.verify_integrity = true;
    restore_options.dry_run = true; // Use dry run for unit test
    
    bool restored = backup_manager_->restoreBackup(backup_id, restore_options);
    EXPECT_TRUE(restored);
    
    // Clean up
    std::filesystem::remove_all(restore_path);
}

TEST_F(UnitBackupSystemTest, BackupDeletion) {
    // Create a backup
    BackupOptions options;
    options.encrypt = false;
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string backup_id = backup_manager_->createBackup(options);
    EXPECT_FALSE(backup_id.empty());
    
    // Verify backup exists
    auto backups_before = backup_manager_->listBackups();
    EXPECT_EQ(backups_before.size(), 1);
    
    // Delete backup
    bool deleted = backup_manager_->deleteBackup(backup_id);
    EXPECT_TRUE(deleted);
    
    // Verify backup was deleted
    auto backups_after = backup_manager_->listBackups();
    EXPECT_EQ(backups_after.size(), 0);
}

TEST_F(UnitBackupSystemTest, BackupListingAndMetadata) {
    // Create multiple backups
    BackupOptions options;
    options.encrypt = false;
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string backup_id1 = backup_manager_->createBackup(options);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    std::string backup_id2 = backup_manager_->createBackup(options);
    
    EXPECT_FALSE(backup_id1.empty());
    EXPECT_FALSE(backup_id2.empty());
    EXPECT_NE(backup_id1, backup_id2);
    
    // List backups
    auto backups = backup_manager_->listBackups();
    EXPECT_EQ(backups.size(), 2);
    
    // Verify metadata
    auto metadata1 = backup_manager_->getBackupMetadata(backup_id1);
    auto metadata2 = backup_manager_->getBackupMetadata(backup_id2);
    
    EXPECT_EQ(metadata1.backup_id, backup_id1);
    EXPECT_EQ(metadata2.backup_id, backup_id2);
    EXPECT_GT(metadata2.timestamp, metadata1.timestamp);
}

TEST_F(UnitBackupSystemTest, UtilityFunctions) {
    // Test backup ID generation
    std::string id1 = generateBackupId();
    std::string id2 = generateBackupId();
    
    EXPECT_FALSE(id1.empty());
    EXPECT_FALSE(id2.empty());
    EXPECT_NE(id1, id2);
    EXPECT_TRUE(id1.find("backup_") == 0);
    
    // Test file checksum calculation
    std::string checksum1 = calculateFileChecksum(test_data_path_ + "/test1.txt");
    std::string checksum2 = calculateFileChecksum(test_data_path_ + "/test1.txt");
    std::string checksum3 = calculateFileChecksum(test_data_path_ + "/test2.txt");
    
    EXPECT_FALSE(checksum1.empty());
    EXPECT_EQ(checksum1, checksum2); // Same file should have same checksum
    EXPECT_NE(checksum1, checksum3); // Different files should have different checksums
    
    // Test path exclusion
    std::vector<std::string> exclude_patterns = {"*.tmp", "cache", "temp"};
    EXPECT_TRUE(isPathExcluded("/path/to/file.tmp", exclude_patterns));
    EXPECT_TRUE(isPathExcluded("/path/cache/file.txt", exclude_patterns));
    EXPECT_FALSE(isPathExcluded("/path/to/file.txt", exclude_patterns));
}

TEST_F(UnitBackupSystemTest, PerformanceRequirements) {
    // Test backup creation performance
    BackupOptions options;
    options.encrypt = false;
    options.include_paths = {test_data_path_};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    EXPECT_PERFORMANCE_WITHIN([&]() {
        std::string backup_id = backup_manager_->createBackup(options);
        EXPECT_FALSE(backup_id.empty());
    }, std::chrono::milliseconds(5000)); // Should complete within 5 seconds
}

TEST_F(UnitBackupSystemTest, ErrorHandling) {
    // Test backup creation with invalid path
    BackupOptions options;
    options.encrypt = false;
    options.include_paths = {"/nonexistent/path"};
    options.include_system_data = false;
    options.include_user_data = false;
    options.include_app_data = false;
    
    std::string backup_id = backup_manager_->createBackup(options);
    // Should handle gracefully - may create empty backup or return empty ID
    
    // Test restore with invalid backup ID
    RestoreOptions restore_options;
    restore_options.target_path = "/tmp/test_restore";
    
    bool restored = backup_manager_->restoreBackup("invalid_backup_id", restore_options);
    EXPECT_FALSE(restored);
    
    // Test verification with invalid backup ID
    bool verified = backup_manager_->verifyBackup("invalid_backup_id");
    EXPECT_FALSE(verified);
}