#include "oaos/backup.h"
#include <iostream>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <thread>

using namespace oaos::backup;

class BackupTest {
public:
    BackupTest() : test_backup_path_("/tmp/test_backups") {
        // Clean up any previous test data
        if (std::filesystem::exists(test_backup_path_)) {
            std::filesystem::remove_all(test_backup_path_);
        }
        
        // Create test data directory
        test_data_path_ = "/tmp/test_data";
        if (std::filesystem::exists(test_data_path_)) {
            std::filesystem::remove_all(test_data_path_);
        }
        std::filesystem::create_directories(test_data_path_);
        
        createTestData();
    }
    
    ~BackupTest() {
        // Clean up test data
        if (std::filesystem::exists(test_backup_path_)) {
            std::filesystem::remove_all(test_backup_path_);
        }
        if (std::filesystem::exists(test_data_path_)) {
            std::filesystem::remove_all(test_data_path_);
        }
    }
    
    void runAllTests() {
        std::cout << "Running backup system tests..." << std::endl;
        
        testBasicBackupCreation();
        testEncryptedBackup();
        testIncrementalBackup();
        testBackupVerification();
        testBackupRestore();
        testBackupDeletion();
        testUtilityFunctions();
        
        std::cout << "All tests passed!" << std::endl;
    }

private:
    std::string test_backup_path_;
    std::string test_data_path_;
    
    void createTestData() {
        // Create some test files
        std::ofstream file1(test_data_path_ + "/file1.txt");
        file1 << "This is test file 1\nWith multiple lines\n";
        file1.close();
        
        std::ofstream file2(test_data_path_ + "/file2.txt");
        file2 << "This is test file 2\nWith different content\n";
        file2.close();
        
        // Create subdirectory with files
        std::filesystem::create_directories(test_data_path_ + "/subdir");
        std::ofstream file3(test_data_path_ + "/subdir/file3.txt");
        file3 << "This is test file 3 in subdirectory\n";
        file3.close();
        
        // Create a larger file for testing
        std::ofstream large_file(test_data_path_ + "/large_file.txt");
        for (int i = 0; i < 1000; ++i) {
            large_file << "Line " << i << " of large file with some content to make it bigger\n";
        }
        large_file.close();
    }
    
    void testBasicBackupCreation() {
        std::cout << "Testing basic backup creation..." << std::endl;
        
        BackupManager manager;
        assert(manager.initialize(test_backup_path_));
        
        BackupOptions options;
        options.encrypt = false;
        options.incremental = false;
        options.include_paths = {test_data_path_};
        options.include_system_data = false;
        options.include_user_data = false;
        options.include_app_data = false;
        
        std::string backup_id = manager.createBackup(options);
        assert(!backup_id.empty());
        
        // Verify backup was created
        auto backups = manager.listBackups();
        assert(backups.size() == 1);
        assert(backups[0].backup_id == backup_id);
        assert(!backups[0].encrypted);
        assert(!backups[0].incremental);
        
        manager.shutdown();
        std::cout << "✓ Basic backup creation test passed" << std::endl;
    }
    
    void testEncryptedBackup() {
        std::cout << "Testing encrypted backup..." << std::endl;
        
        BackupManager manager;
        assert(manager.initialize(test_backup_path_));
        
        BackupOptions options;
        options.encrypt = true;
        options.encryption_key = "test_encryption_key_123";
        options.incremental = false;
        options.include_paths = {test_data_path_};
        options.include_system_data = false;
        options.include_user_data = false;
        options.include_app_data = false;
        
        std::string backup_id = manager.createBackup(options);
        assert(!backup_id.empty());
        
        // Verify backup metadata
        auto metadata = manager.getBackupMetadata(backup_id);
        assert(metadata.encrypted);
        
        manager.shutdown();
        std::cout << "✓ Encrypted backup test passed" << std::endl;
    }
    
    void testIncrementalBackup() {
        std::cout << "Testing incremental backup..." << std::endl;
        
        BackupManager manager;
        assert(manager.initialize(test_backup_path_));
        
        // Create first backup
        BackupOptions options;
        options.encrypt = false;
        options.incremental = true;
        options.include_paths = {test_data_path_};
        options.include_system_data = false;
        options.include_user_data = false;
        options.include_app_data = false;
        
        std::string backup_id1 = manager.createBackup(options);
        assert(!backup_id1.empty());
        
        // Wait a bit and modify a file
        std::this_thread::sleep_for(std::chrono::seconds(1));
        std::ofstream modified_file(test_data_path_ + "/file1.txt", std::ios::app);
        modified_file << "Additional content for incremental test\n";
        modified_file.close();
        
        // Create incremental backup
        std::string backup_id2 = manager.createBackup(options);
        assert(!backup_id2.empty());
        assert(backup_id1 != backup_id2);
        
        // Verify incremental backup metadata
        auto metadata2 = manager.getBackupMetadata(backup_id2);
        assert(metadata2.incremental);
        assert(metadata2.parent_backup_id == backup_id1);
        
        manager.shutdown();
        std::cout << "✓ Incremental backup test passed" << std::endl;
    }
    
    void testBackupVerification() {
        std::cout << "Testing backup verification..." << std::endl;
        
        BackupManager manager;
        assert(manager.initialize(test_backup_path_));
        
        // Get existing backup
        auto backups = manager.listBackups();
        assert(!backups.empty());
        
        std::string backup_id = backups[0].backup_id;
        
        // Verify backup
        bool verified = manager.verifyBackup(backup_id);
        assert(verified);
        
        manager.shutdown();
        std::cout << "✓ Backup verification test passed" << std::endl;
    }
    
    void testBackupRestore() {
        std::cout << "Testing backup restore..." << std::endl;
        
        BackupManager manager;
        assert(manager.initialize(test_backup_path_));
        
        // Get existing backup
        auto backups = manager.listBackups();
        assert(!backups.empty());
        
        std::string backup_id = backups[0].backup_id;
        
        // Create restore target directory
        std::string restore_path = "/tmp/test_restore";
        if (std::filesystem::exists(restore_path)) {
            std::filesystem::remove_all(restore_path);
        }
        
        RestoreOptions options;
        options.target_path = restore_path;
        options.verify_integrity = true;
        options.restore_permissions = true;
        options.dry_run = true; // Use dry run for testing
        
        bool restored = manager.restoreBackup(backup_id, options);
        assert(restored);
        
        // Clean up
        if (std::filesystem::exists(restore_path)) {
            std::filesystem::remove_all(restore_path);
        }
        
        manager.shutdown();
        std::cout << "✓ Backup restore test passed" << std::endl;
    }
    
    void testBackupDeletion() {
        std::cout << "Testing backup deletion..." << std::endl;
        
        BackupManager manager;
        assert(manager.initialize(test_backup_path_));
        
        // Get existing backups
        auto backups = manager.listBackups();
        size_t initial_count = backups.size();
        assert(initial_count > 0);
        
        std::string backup_id = backups[0].backup_id;
        
        // Delete backup
        bool deleted = manager.deleteBackup(backup_id);
        assert(deleted);
        
        // Verify backup was deleted
        auto remaining_backups = manager.listBackups();
        assert(remaining_backups.size() == initial_count - 1);
        
        // Verify specific backup is gone
        auto metadata = manager.getBackupMetadata(backup_id);
        assert(metadata.backup_id.empty());
        
        manager.shutdown();
        std::cout << "✓ Backup deletion test passed" << std::endl;
    }
    
    void testUtilityFunctions() {
        std::cout << "Testing utility functions..." << std::endl;
        
        // Test backup ID generation
        std::string id1 = generateBackupId();
        std::string id2 = generateBackupId();
        assert(!id1.empty());
        assert(!id2.empty());
        assert(id1 != id2);
        assert(id1.find("backup_") == 0);
        
        // Test file checksum calculation
        std::string checksum1 = calculateFileChecksum(test_data_path_ + "/file1.txt");
        std::string checksum2 = calculateFileChecksum(test_data_path_ + "/file1.txt");
        std::string checksum3 = calculateFileChecksum(test_data_path_ + "/file2.txt");
        
        assert(!checksum1.empty());
        assert(checksum1 == checksum2); // Same file should have same checksum
        assert(checksum1 != checksum3); // Different files should have different checksums
        
        // Test path exclusion
        std::vector<std::string> exclude_patterns = {"*.tmp", "cache", "temp"};
        assert(isPathExcluded("/path/to/file.tmp", exclude_patterns));
        assert(isPathExcluded("/path/cache/file.txt", exclude_patterns));
        assert(!isPathExcluded("/path/to/file.txt", exclude_patterns));
        
        std::cout << "✓ Utility functions test passed" << std::endl;
    }
};

int main() {
    try {
        BackupTest test;
        test.runAllTests();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Test failed with unknown exception" << std::endl;
        return 1;
    }
}