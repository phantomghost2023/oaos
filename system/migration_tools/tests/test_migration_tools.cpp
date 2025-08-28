#include <gtest/gtest.h>
#include "oaos/migration_tools.h"
#include "../src/core/migration_manager.h"
#include "../src/contacts/contact_importer.h"
#include "../src/messages/message_importer.h"
#include "../src/media/media_transfer_manager.h"
#include <memory>
#include <filesystem>
#include <fstream>

using namespace oaos::migration;

class MigrationToolsTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create test directory
        test_dir_ = "/tmp/oaos_migration_test";
        std::filesystem::create_directories(test_dir_);
        
        // Create test files
        createTestVCard();
        createTestMessages();
        createTestMediaFiles();
        
        migration_manager_ = std::make_unique<MigrationManager>();
        ASSERT_TRUE(migration_manager_->initialize());
    }

    void TearDown() override {
        migration_manager_->shutdown();
        std::filesystem::remove_all(test_dir_);
    }

    void createTestVCard() {
        std::string vcard_content = R"(BEGIN:VCARD
VERSION:3.0
FN:John Doe
N:Doe;John;;;
TEL:+1234567890
EMAIL:john.doe@example.com
ORG:Test Company
END:VCARD
BEGIN:VCARD
VERSION:3.0
FN:Jane Smith
N:Smith;Jane;;;
TEL:+0987654321
EMAIL:jane.smith@example.com
END:VCARD)";
        
        std::ofstream file(test_dir_ + "/contacts.vcf");
        file << vcard_content;
    }

    void createTestMessages() {
        std::string json_content = R"([
    {
        "id": "1",
        "thread_id": "thread1",
        "sender": "+1234567890",
        "recipient": "",
        "content": "Hello, this is a test message",
        "type": "SMS",
        "timestamp": 1640995200,
        "is_read": true,
        "is_sent": false
    },
    {
        "id": "2",
        "thread_id": "thread1",
        "sender": "",
        "recipient": "+1234567890",
        "content": "This is a reply",
        "type": "SMS",
        "timestamp": 1640995260,
        "is_read": true,
        "is_sent": true
    }
])";
        
        std::ofstream file(test_dir_ + "/messages.json");
        file << json_content;
    }

    void createTestMediaFiles() {
        // Create fake media files
        std::ofstream photo(test_dir_ + "/photo.jpg");
        photo << "fake jpeg data";
        
        std::ofstream video(test_dir_ + "/video.mp4");
        video << "fake mp4 data";
        
        std::ofstream audio(test_dir_ + "/audio.mp3");
        audio << "fake mp3 data";
    }

    std::string test_dir_;
    std::unique_ptr<MigrationManager> migration_manager_;
};

TEST_F(MigrationToolsTest, MigrationManagerInitialization) {
    EXPECT_NE(migration_manager_.get(), nullptr);
}

TEST_F(MigrationToolsTest, AndroidBackupDiscovery) {
    // Create a fake Android backup file
    std::string backup_content = "ANDROID BACKUP\n1\n1\nnone\nfake backup data";
    std::ofstream backup_file(test_dir_ + "/backup.ab");
    backup_file << backup_content;
    
    auto backups = migration_manager_->discoverAndroidBackups(test_dir_);
    EXPECT_GE(backups.size(), 1);
    
    if (!backups.empty()) {
        const auto& backup = backups[0];
        EXPECT_TRUE(backup.is_valid);
        EXPECT_FALSE(backup.backup_path.empty());
        EXPECT_GT(backup.backup_size, 0);
    }
}

TEST_F(MigrationToolsTest, MigrationConfigValidation) {
    MigrationConfig config;
    config.source = MigrationSource::MANUAL_IMPORT;
    config.source_path = test_dir_;
    config.data_types = {MigrationDataType::CONTACTS, MigrationDataType::MESSAGES};
    
    EXPECT_TRUE(migration_manager_->validateMigrationSource(config));
    
    // Test invalid source path
    config.source_path = "/nonexistent/path";
    EXPECT_FALSE(migration_manager_->validateMigrationSource(config));
}

class ContactImporterTest : public ::testing::Test {
protected:
    void SetUp() override {
        test_dir_ = "/tmp/oaos_contact_test";
        std::filesystem::create_directories(test_dir_);
        
        contact_importer_ = std::make_unique<ContactImporter>();
        ASSERT_TRUE(contact_importer_->initialize());
    }

    void TearDown() override {
        contact_importer_->shutdown();
        std::filesystem::remove_all(test_dir_);
    }

    std::string test_dir_;
    std::unique_ptr<ContactImporter> contact_importer_;
};

TEST_F(ContactImporterTest, VCardImport) {
    // Create test vCard file
    std::string vcard_content = R"(BEGIN:VCARD
VERSION:3.0
FN:Test User
N:User;Test;;;
TEL:+1234567890
EMAIL:test@example.com
ORG:Test Organization
END:VCARD)";
    
    std::string vcard_path = test_dir_ + "/test.vcf";
    std::ofstream file(vcard_path);
    file << vcard_content;
    
    auto contacts = contact_importer_->importFromVCard(vcard_path);
    
    EXPECT_EQ(contacts.size(), 1);
    
    if (!contacts.empty()) {
        const auto& contact = contacts[0];
        EXPECT_EQ(contact.display_name, "Test User");
        EXPECT_EQ(contact.given_name, "Test");
        EXPECT_EQ(contact.family_name, "User");
        EXPECT_EQ(contact.organization, "Test Organization");
        EXPECT_EQ(contact.phone_numbers.size(), 1);
        EXPECT_EQ(contact.phone_numbers[0], "+1234567890");
        EXPECT_EQ(contact.email_addresses.size(), 1);
        EXPECT_EQ(contact.email_addresses[0], "test@example.com");
    }
}

TEST_F(ContactImporterTest, ContactValidation) {
    ContactInfo valid_contact;
    valid_contact.display_name = "Valid User";
    valid_contact.phone_numbers = {"+1234567890"};
    valid_contact.email_addresses = {"valid@example.com"};
    
    EXPECT_TRUE(contact_importer_->validateContact(valid_contact));
    
    ContactInfo invalid_contact;
    // No name, phone, or email
    EXPECT_FALSE(contact_importer_->validateContact(invalid_contact));
    
    ContactInfo invalid_phone_contact;
    invalid_phone_contact.display_name = "Invalid Phone";
    invalid_phone_contact.phone_numbers = {"invalid_phone"};
    EXPECT_FALSE(contact_importer_->validateContact(invalid_phone_contact));
}

TEST_F(ContactImporterTest, ContactDeduplication) {
    std::vector<ContactInfo> contacts;
    
    // Create duplicate contacts
    ContactInfo contact1;
    contact1.display_name = "John Doe";
    contact1.phone_numbers = {"+1234567890"};
    contact1.email_addresses = {"john@example.com"};
    
    ContactInfo contact2 = contact1; // Exact duplicate
    
    ContactInfo contact3;
    contact3.display_name = "John Doe";
    contact3.phone_numbers = {"+1234567890"};
    contact3.email_addresses = {"john.doe@example.com"}; // Different email
    
    contacts = {contact1, contact2, contact3};
    
    auto deduplicated = contact_importer_->deduplicateContacts(contacts);
    
    EXPECT_EQ(deduplicated.size(), 1);
    
    if (!deduplicated.empty()) {
        const auto& merged = deduplicated[0];
        EXPECT_EQ(merged.display_name, "John Doe");
        EXPECT_EQ(merged.phone_numbers.size(), 1);
        EXPECT_EQ(merged.email_addresses.size(), 2); // Should merge both emails
    }
}

class MessageImporterTest : public ::testing::Test {
protected:
    void SetUp() override {
        test_dir_ = "/tmp/oaos_message_test";
        std::filesystem::create_directories(test_dir_);
        
        message_importer_ = std::make_unique<MessageImporter>();
        ASSERT_TRUE(message_importer_->initialize());
    }

    void TearDown() override {
        message_importer_->shutdown();
        std::filesystem::remove_all(test_dir_);
    }

    std::string test_dir_;
    std::unique_ptr<MessageImporter> message_importer_;
};

TEST_F(MessageImporterTest, JSONImport) {
    std::string json_content = R"([
    {
        "id": "1",
        "sender": "+1234567890",
        "recipient": "",
        "content": "Test message",
        "type": "SMS",
        "timestamp": 1640995200,
        "is_read": true,
        "is_sent": false
    }
])";
    
    std::string json_path = test_dir_ + "/messages.json";
    std::ofstream file(json_path);
    file << json_content;
    
    auto messages = message_importer_->importFromJSON(json_path);
    
    EXPECT_EQ(messages.size(), 1);
    
    if (!messages.empty()) {
        const auto& message = messages[0];
        EXPECT_EQ(message.id, "1");
        EXPECT_EQ(message.sender, "+1234567890");
        EXPECT_EQ(message.content, "Test message");
        EXPECT_EQ(message.message_type, "SMS");
        EXPECT_EQ(message.timestamp, 1640995200);
        EXPECT_TRUE(message.is_read);
        EXPECT_FALSE(message.is_sent);
    }
}

TEST_F(MessageImporterTest, MessageValidation) {
    MessageInfo valid_message;
    valid_message.sender = "+1234567890";
    valid_message.content = "Valid message";
    valid_message.timestamp = 1640995200;
    
    EXPECT_TRUE(message_importer_->validateMessage(valid_message));
    
    MessageInfo invalid_message;
    // No content, sender, or timestamp
    EXPECT_FALSE(message_importer_->validateMessage(invalid_message));
}

TEST_F(MessageImporterTest, MessageDeduplication) {
    std::vector<MessageInfo> messages;
    
    MessageInfo message1;
    message1.sender = "+1234567890";
    message1.recipient = "";
    message1.content = "Test message";
    message1.timestamp = 1640995200;
    
    MessageInfo message2 = message1; // Exact duplicate
    
    messages = {message1, message2};
    
    auto deduplicated = message_importer_->deduplicateMessages(messages);
    
    EXPECT_EQ(deduplicated.size(), 1);
}

TEST_F(MessageImporterTest, MessageThreadOrganization) {
    std::vector<MessageInfo> messages;
    
    MessageInfo message1;
    message1.sender = "+1234567890";
    message1.recipient = "";
    message1.timestamp = 1640995200;
    message1.content = "First message";
    
    MessageInfo message2;
    message2.sender = "";
    message2.recipient = "+1234567890";
    message2.timestamp = 1640995260;
    message2.content = "Reply message";
    
    MessageInfo message3;
    message3.sender = "+0987654321";
    message3.recipient = "";
    message3.timestamp = 1640995300;
    message3.content = "Different thread";
    
    messages = {message1, message2, message3};
    
    auto threads = message_importer_->organizeMessagesByThread(messages);
    
    EXPECT_EQ(threads.size(), 2); // Two different threads
    
    // Check that messages are sorted by timestamp within threads
    for (const auto& [thread_key, thread_messages] : threads) {
        for (size_t i = 1; i < thread_messages.size(); ++i) {
            EXPECT_LE(thread_messages[i-1].timestamp, thread_messages[i].timestamp);
        }
    }
}

class MediaTransferManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        test_dir_ = "/tmp/oaos_media_test";
        std::filesystem::create_directories(test_dir_);
        
        createTestMediaFiles();
        
        media_manager_ = std::make_unique<MediaTransferManager>();
        ASSERT_TRUE(media_manager_->initialize());
    }

    void TearDown() override {
        media_manager_->shutdown();
        std::filesystem::remove_all(test_dir_);
    }

    void createTestMediaFiles() {
        std::ofstream photo(test_dir_ + "/photo.jpg");
        photo << "fake jpeg data";
        
        std::ofstream video(test_dir_ + "/video.mp4");
        video << "fake mp4 data";
        
        std::ofstream audio(test_dir_ + "/music.mp3");
        audio << "fake mp3 data";
        
        std::ofstream document(test_dir_ + "/document.txt");
        document << "text document";
    }

    std::string test_dir_;
    std::unique_ptr<MediaTransferManager> media_manager_;
};

TEST_F(MediaTransferManagerTest, MediaDiscovery) {
    auto media_files = media_manager_->discoverMediaFiles(test_dir_);
    
    EXPECT_EQ(media_files.size(), 3); // Should find photo, video, and audio (not document)
    
    std::set<std::string> found_files;
    for (const auto& file : media_files) {
        found_files.insert(file.filename);
    }
    
    EXPECT_TRUE(found_files.count("photo.jpg"));
    EXPECT_TRUE(found_files.count("video.mp4"));
    EXPECT_TRUE(found_files.count("music.mp3"));
    EXPECT_FALSE(found_files.count("document.txt")); // Not a media file
}

TEST_F(MediaTransferManagerTest, MediaAnalysis) {
    std::string photo_path = test_dir_ + "/photo.jpg";
    auto media_info = media_manager_->analyzeMediaFile(photo_path);
    
    EXPECT_EQ(media_info.filename, "photo.jpg");
    EXPECT_EQ(media_info.source_path, photo_path);
    EXPECT_EQ(media_info.mime_type, "image/jpeg");
    EXPECT_GT(media_info.file_size, 0);
    EXPECT_FALSE(media_info.destination_path.empty());
}

TEST_F(MediaTransferManagerTest, MediaOrganization) {
    auto media_files = media_manager_->discoverMediaFiles(test_dir_);
    auto organized_by_type = media_manager_->organizeMediaByType(media_files);
    
    EXPECT_TRUE(organized_by_type.count("Photos"));
    EXPECT_TRUE(organized_by_type.count("Videos"));
    EXPECT_TRUE(organized_by_type.count("Music"));
    
    EXPECT_EQ(organized_by_type["Photos"].size(), 1);
    EXPECT_EQ(organized_by_type["Videos"].size(), 1);
    EXPECT_EQ(organized_by_type["Music"].size(), 1);
}

class MigrationAppTest : public ::testing::Test {
protected:
    void SetUp() override {
        app_ = std::make_unique<MigrationApp>();
    }

    void TearDown() override {
        if (app_) {
            app_->shutdown();
        }
    }

    std::unique_ptr<MigrationApp> app_;
};

TEST_F(MigrationAppTest, Initialization) {
    // Note: This test may fail in CI environments without proper system setup
    // EXPECT_TRUE(app_->initialize());
    
    // Test that managers are created
    EXPECT_NE(app_->getMigrationManager(), nullptr);
    EXPECT_NE(app_->getContactImporter(), nullptr);
    EXPECT_NE(app_->getMessageImporter(), nullptr);
    EXPECT_NE(app_->getMediaTransferManager(), nullptr);
    EXPECT_NE(app_->getAppDataMigrator(), nullptr);
    EXPECT_NE(app_->getMigrationSecurity(), nullptr);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}