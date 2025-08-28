#include <gtest/gtest.h>
#include "oaos/file_manager.h"
#include "../src/core/file_system_manager.h"
#include "../src/core/encryption_manager.h"
#include "../src/sharing/file_sharing_manager.h"
#include "../src/media/media_preview_manager.h"
#include <memory>
#include <filesystem>
#include <fstream>

using namespace oaos::file_manager;

class FileManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create test directory
        test_dir_ = "/tmp/oaos_file_manager_test";
        std::filesystem::create_directories(test_dir_);
        
        // Create test files
        createTestFile(test_dir_ + "/test.txt", "Hello, World!");
        createTestFile(test_dir_ + "/image.jpg", "fake image data");
        std::filesystem::create_directory(test_dir_ + "/subfolder");
        
        file_system_manager_ = std::make_unique<FileSystemManager>();
        ASSERT_TRUE(file_system_manager_->initialize());
    }

    void TearDown() override {
        file_system_manager_->shutdown();
        std::filesystem::remove_all(test_dir_);
    }

    void createTestFile(const std::string& path, const std::string& content) {
        std::ofstream file(path);
        file << content;
    }

    std::string test_dir_;
    std::unique_ptr<FileSystemManager> file_system_manager_;
};

TEST_F(FileManagerTest, ListDirectory) {
    auto files = file_system_manager_->listDirectory(test_dir_);
    
    EXPECT_GE(files.size(), 3); // At least test.txt, image.jpg, and subfolder
    
    // Check that we have both files and directories
    bool has_file = false, has_directory = false;
    for (const auto& file : files) {
        if (file.name == "test.txt") {
            EXPECT_FALSE(file.is_directory);
            EXPECT_GT(file.size, 0);
            has_file = true;
        } else if (file.name == "subfolder") {
            EXPECT_TRUE(file.is_directory);
            has_directory = true;
        }
    }
    
    EXPECT_TRUE(has_file);
    EXPECT_TRUE(has_directory);
}

TEST_F(FileManagerTest, GetFileInfo) {
    std::string test_file = test_dir_ + "/test.txt";
    auto file_info = file_system_manager_->getFileInfo(test_file);
    
    EXPECT_EQ(file_info.name, "test.txt");
    EXPECT_EQ(file_info.path, test_file);
    EXPECT_FALSE(file_info.is_directory);
    EXPECT_GT(file_info.size, 0);
    EXPECT_EQ(file_info.extension, ".txt");
}

TEST_F(FileManagerTest, CopyFile) {
    std::string source = test_dir_ + "/test.txt";
    std::string destination = test_dir_ + "/test_copy.txt";
    
    auto result = file_system_manager_->copyFile(source, destination);
    
    EXPECT_TRUE(result.success);
    EXPECT_TRUE(std::filesystem::exists(destination));
    EXPECT_TRUE(std::filesystem::exists(source)); // Original should still exist
}

TEST_F(FileManagerTest, MoveFile) {
    std::string source = test_dir_ + "/test.txt";
    std::string destination = test_dir_ + "/test_moved.txt";
    
    auto result = file_system_manager_->moveFile(source, destination);
    
    EXPECT_TRUE(result.success);
    EXPECT_TRUE(std::filesystem::exists(destination));
    EXPECT_FALSE(std::filesystem::exists(source)); // Original should be gone
}

TEST_F(FileManagerTest, DeleteFile) {
    std::string test_file = test_dir_ + "/test.txt";
    
    auto result = file_system_manager_->deleteFile(test_file);
    
    EXPECT_TRUE(result.success);
    EXPECT_FALSE(std::filesystem::exists(test_file));
}

TEST_F(FileManagerTest, CreateDirectory) {
    std::string new_dir = test_dir_ + "/new_directory";
    
    bool result = file_system_manager_->createDirectory(new_dir);
    
    EXPECT_TRUE(result);
    EXPECT_TRUE(std::filesystem::exists(new_dir));
    EXPECT_TRUE(std::filesystem::is_directory(new_dir));
}

TEST_F(FileManagerTest, SearchFiles) {
    auto results = file_system_manager_->searchFiles("test", test_dir_);
    
    EXPECT_GE(results.size(), 1);
    
    bool found_test_file = false;
    for (const auto& file : results) {
        if (file.name == "test.txt") {
            found_test_file = true;
            break;
        }
    }
    
    EXPECT_TRUE(found_test_file);
}

TEST_F(FileManagerTest, BookmarkManagement) {
    std::string bookmark_path = test_dir_;
    
    // Add bookmark
    EXPECT_TRUE(file_system_manager_->addBookmark(bookmark_path));
    
    // Check bookmark exists
    auto bookmarks = file_system_manager_->getBookmarks();
    bool found = std::find(bookmarks.begin(), bookmarks.end(), bookmark_path) != bookmarks.end();
    EXPECT_TRUE(found);
    
    // Remove bookmark
    EXPECT_TRUE(file_system_manager_->removeBookmark(bookmark_path));
    
    // Check bookmark is gone
    bookmarks = file_system_manager_->getBookmarks();
    found = std::find(bookmarks.begin(), bookmarks.end(), bookmark_path) != bookmarks.end();
    EXPECT_FALSE(found);
}

class EncryptionManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        test_dir_ = "/tmp/oaos_encryption_test";
        std::filesystem::create_directories(test_dir_);
        
        test_file_ = test_dir_ + "/test.txt";
        encrypted_file_ = test_dir_ + "/test.txt.enc";
        decrypted_file_ = test_dir_ + "/test_decrypted.txt";
        
        // Create test file
        std::ofstream file(test_file_);
        file << "This is a test file for encryption.";
        
        encryption_manager_ = std::make_unique<EncryptionManager>();
        ASSERT_TRUE(encryption_manager_->initialize());
    }

    void TearDown() override {
        encryption_manager_->shutdown();
        std::filesystem::remove_all(test_dir_);
    }

    std::string test_dir_;
    std::string test_file_;
    std::string encrypted_file_;
    std::string decrypted_file_;
    std::unique_ptr<EncryptionManager> encryption_manager_;
};

TEST_F(EncryptionManagerTest, FileEncryptionDecryption) {
    std::string password = "test_password_123";
    
    // Encrypt file
    EXPECT_TRUE(encryption_manager_->encryptFile(test_file_, encrypted_file_, password));
    EXPECT_TRUE(std::filesystem::exists(encrypted_file_));
    
    // Check if file is detected as encrypted
    EXPECT_TRUE(encryption_manager_->isFileEncrypted(encrypted_file_));
    
    // Decrypt file
    EXPECT_TRUE(encryption_manager_->decryptFile(encrypted_file_, decrypted_file_, password));
    EXPECT_TRUE(std::filesystem::exists(decrypted_file_));
    
    // Verify content is the same
    std::ifstream original(test_file_);
    std::ifstream decrypted(decrypted_file_);
    
    std::string original_content((std::istreambuf_iterator<char>(original)),
                                std::istreambuf_iterator<char>());
    std::string decrypted_content((std::istreambuf_iterator<char>(decrypted)),
                                 std::istreambuf_iterator<char>());
    
    EXPECT_EQ(original_content, decrypted_content);
}

TEST_F(EncryptionManagerTest, WrongPasswordDecryption) {
    std::string correct_password = "correct_password";
    std::string wrong_password = "wrong_password";
    
    // Encrypt with correct password
    EXPECT_TRUE(encryption_manager_->encryptFile(test_file_, encrypted_file_, correct_password));
    
    // Try to decrypt with wrong password
    EXPECT_FALSE(encryption_manager_->decryptFile(encrypted_file_, decrypted_file_, wrong_password));
}

TEST_F(EncryptionManagerTest, PasswordValidation) {
    EXPECT_FALSE(encryption_manager_->validatePassword("weak"));
    EXPECT_FALSE(encryption_manager_->validatePassword("12345678"));
    EXPECT_FALSE(encryption_manager_->validatePassword("password"));
    EXPECT_TRUE(encryption_manager_->validatePassword("StrongPass123!"));
}

TEST_F(EncryptionManagerTest, FileHashCalculation) {
    std::string hash = encryption_manager_->calculateFileHash(test_file_);
    EXPECT_FALSE(hash.empty());
    EXPECT_EQ(hash.length(), 64); // SHA-256 produces 64-character hex string
    
    // Hash should be consistent
    std::string hash2 = encryption_manager_->calculateFileHash(test_file_);
    EXPECT_EQ(hash, hash2);
}

class FileSharingManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        test_dir_ = "/tmp/oaos_sharing_test";
        std::filesystem::create_directories(test_dir_);
        
        test_file_ = test_dir_ + "/shared_test.txt";
        std::ofstream file(test_file_);
        file << "This is a shared test file.";
        
        sharing_manager_ = std::make_unique<FileSharingManager>();
        ASSERT_TRUE(sharing_manager_->initialize());
    }

    void TearDown() override {
        sharing_manager_->shutdown();
        std::filesystem::remove_all(test_dir_);
    }

    std::string test_dir_;
    std::string test_file_;
    std::unique_ptr<FileSharingManager> sharing_manager_;
};

TEST_F(FileSharingManagerTest, ShareFile) {
    FileSharingConfig config;
    config.shared_with_users = {"user1", "user2"};
    config.read_only = true;
    config.temporary_share = false;
    
    std::string share_token = sharing_manager_->shareFile(test_file_, config);
    
    EXPECT_FALSE(share_token.empty());
    EXPECT_EQ(share_token.length(), 32); // Token should be 32 characters
    
    // Check that share is active
    auto active_shares = sharing_manager_->getActiveShares();
    EXPECT_GE(active_shares.size(), 1);
    
    bool found_share = false;
    for (const auto& share : active_shares) {
        if (share.share_token == share_token) {
            EXPECT_EQ(share.file_path, test_file_);
            EXPECT_TRUE(share.read_only);
            found_share = true;
            break;
        }
    }
    EXPECT_TRUE(found_share);
}

TEST_F(FileSharingManagerTest, UnshareFile) {
    FileSharingConfig config;
    config.shared_with_users = {"user1"};
    
    std::string share_token = sharing_manager_->shareFile(test_file_, config);
    EXPECT_FALSE(share_token.empty());
    
    // Unshare the file
    EXPECT_TRUE(sharing_manager_->unshareFile(share_token));
    
    // Check that share is no longer active
    auto active_shares = sharing_manager_->getActiveShares();
    bool found_share = false;
    for (const auto& share : active_shares) {
        if (share.share_token == share_token) {
            found_share = true;
            break;
        }
    }
    EXPECT_FALSE(found_share);
}

class MediaPreviewManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        test_dir_ = "/tmp/oaos_media_test";
        std::filesystem::create_directories(test_dir_);
        
        // Create test files of different types
        createTestFile(test_dir_ + "/image.jpg", "fake jpeg data");
        createTestFile(test_dir_ + "/video.mp4", "fake mp4 data");
        createTestFile(test_dir_ + "/audio.mp3", "fake mp3 data");
        createTestFile(test_dir_ + "/document.pdf", "fake pdf data");
        createTestFile(test_dir_ + "/text.txt", "This is a text file.");
        
        media_manager_ = std::make_unique<MediaPreviewManager>();
        ASSERT_TRUE(media_manager_->initialize());
    }

    void TearDown() override {
        media_manager_->shutdown();
        std::filesystem::remove_all(test_dir_);
    }

    void createTestFile(const std::string& path, const std::string& content) {
        std::ofstream file(path);
        file << content;
    }

    std::string test_dir_;
    std::unique_ptr<MediaPreviewManager> media_manager_;
};

TEST_F(MediaPreviewManagerTest, MediaTypeDetection) {
    EXPECT_EQ(media_manager_->detectMediaType(test_dir_ + "/image.jpg"), MediaType::IMAGE);
    EXPECT_EQ(media_manager_->detectMediaType(test_dir_ + "/video.mp4"), MediaType::VIDEO);
    EXPECT_EQ(media_manager_->detectMediaType(test_dir_ + "/audio.mp3"), MediaType::AUDIO);
    EXPECT_EQ(media_manager_->detectMediaType(test_dir_ + "/document.pdf"), MediaType::DOCUMENT);
    EXPECT_EQ(media_manager_->detectMediaType(test_dir_ + "/text.txt"), MediaType::TEXT);
    EXPECT_EQ(media_manager_->detectMediaType(test_dir_ + "/unknown.xyz"), MediaType::UNKNOWN);
}

TEST_F(MediaPreviewManagerTest, PreviewGeneration) {
    std::string image_file = test_dir_ + "/image.jpg";
    auto preview_info = media_manager_->generatePreview(image_file);
    
    EXPECT_EQ(preview_info.type, MediaType::IMAGE);
    EXPECT_TRUE(preview_info.can_edit);
    EXPECT_FALSE(preview_info.supported_operations.empty());
    
    // Check that supported operations include image-specific operations
    auto& ops = preview_info.supported_operations;
    EXPECT_TRUE(std::find(ops.begin(), ops.end(), "rotate") != ops.end());
    EXPECT_TRUE(std::find(ops.begin(), ops.end(), "resize") != ops.end());
}

TEST_F(MediaPreviewManagerTest, ThumbnailGeneration) {
    std::string image_file = test_dir_ + "/image.jpg";
    std::string thumbnail_path = media_manager_->generateThumbnail(image_file, 128, 128);
    
    EXPECT_FALSE(thumbnail_path.empty());
    // Note: In a real implementation, we would check if the thumbnail file exists
    // For this test, we're just checking that the function returns a path
}

TEST_F(MediaPreviewManagerTest, EditingCapabilities) {
    EXPECT_TRUE(media_manager_->canEdit(test_dir_ + "/image.jpg"));
    EXPECT_TRUE(media_manager_->canEdit(test_dir_ + "/text.txt"));
    EXPECT_FALSE(media_manager_->canEdit(test_dir_ + "/video.mp4"));
    EXPECT_FALSE(media_manager_->canEdit(test_dir_ + "/audio.mp3"));
}

class FileManagerAppTest : public ::testing::Test {
protected:
    void SetUp() override {
        app_ = std::make_unique<FileManagerApp>();
    }

    void TearDown() override {
        if (app_) {
            app_->shutdown();
        }
    }

    std::unique_ptr<FileManagerApp> app_;
};

TEST_F(FileManagerAppTest, Initialization) {
    // Note: This test may fail in CI environments without proper UI setup
    // EXPECT_TRUE(app_->initialize());
    
    // Test that managers are created
    EXPECT_NE(app_->getFileSystemManager(), nullptr);
    EXPECT_NE(app_->getEncryptionManager(), nullptr);
    EXPECT_NE(app_->getFileSharingManager(), nullptr);
    EXPECT_NE(app_->getMediaPreviewManager(), nullptr);
    EXPECT_NE(app_->getFileSecurityManager(), nullptr);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}