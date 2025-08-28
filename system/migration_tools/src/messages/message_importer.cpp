#include "message_importer.h"
#include "oaos/migration_tools.h"
#include "oaos/privacy.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <regex>
#include <sqlite3.h>
#include <json/json.h>

namespace oaos {
namespace migration {

class MessageImporter {
public:
    MessageImporter() = default;

    bool initialize() {
        try {
            // Initialize message database connection
            initializeMessageDatabase();
            return true;
        } catch (const std::exception& e) {
            std::cerr << "Failed to initialize message importer: " << e.what() << std::endl;
            return false;
        }
    }

    void shutdown() {
        if (message_db_) {
            sqlite3_close(message_db_);
            message_db_ = nullptr;
        }
    }

    // Import messages from various sources
    std::vector<MessageInfo> importFromAndroidBackup(const std::string& backup_path) {
        std::vector<MessageInfo> messages;
        
        try {
            // Extract SMS/MMS database from Android backup
            std::string sms_db_path = extractSmsDatabase(backup_path);
            if (sms_db_path.empty()) {
                throw std::runtime_error("No SMS database found in backup");
            }
            
            messages = parseAndroidSmsDatabase(sms_db_path);
            
            std::cout << "Imported " << messages.size() << " messages from Android backup" << std::endl;
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to import from Android backup: " << e.what() << std::endl;
        }
        
        return messages;
    }

    std::vector<MessageInfo> importFromGoogleTakeout(const std::string& takeout_path) {
        std::vector<MessageInfo> messages;
        
        try {
            // Look for Google Messages data
            std::string messages_path = findGoogleMessagesData(takeout_path);
            if (messages_path.empty()) {
                throw std::runtime_error("No Google Messages data found");
            }
            
            messages = parseGoogleMessagesData(messages_path);
            
            std::cout << "Imported " << messages.size() << " messages from Google Takeout" << std::endl;
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to import Google messages: " << e.what() << std::endl;
        }
        
        return messages;
    }

    std::vector<MessageInfo> importFromXML(const std::string& xml_path) {
        std::vector<MessageInfo> messages;
        
        try {
            // Parse SMS Backup & Restore XML format
            messages = parseXmlMessages(xml_path);
            
            std::cout << "Imported " << messages.size() << " messages from XML file" << std::endl;
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to import XML messages: " << e.what() << std::endl;
        }
        
        return messages;
    }

    std::vector<MessageInfo> importFromJSON(const std::string& json_path) {
        std::vector<MessageInfo> messages;
        
        try {
            std::ifstream file(json_path);
            if (!file.is_open()) {
                throw std::runtime_error("Cannot open JSON file: " + json_path);
            }
            
            Json::Value root;
            file >> root;
            
            if (root.isArray()) {
                for (const auto& message_json : root) {
                    MessageInfo message = parseJsonMessage(message_json);
                    if (validateMessage(message)) {
                        messages.push_back(message);
                    }
                }
            }
            
            std::cout << "Imported " << messages.size() << " messages from JSON file" << std::endl;
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to import JSON messages: " << e.what() << std::endl;
        }
        
        return messages;
    }

    // Message validation and processing
    std::vector<MessageInfo> deduplicateMessages(const std::vector<MessageInfo>& messages) {
        std::vector<MessageInfo> deduplicated;
        std::set<std::string> seen_messages;
        
        for (const auto& message : messages) {
            std::string key = generateMessageKey(message);
            
            if (seen_messages.find(key) == seen_messages.end()) {
                seen_messages.insert(key);
                deduplicated.push_back(message);
            }
        }
        
        std::cout << "Deduplicated " << messages.size() << " messages to " 
                  << deduplicated.size() << " unique messages" << std::endl;
        
        return deduplicated;
    }

    bool validateMessage(const MessageInfo& message) {
        // Basic validation
        if (message.content.empty()) {
            return false;
        }
        
        if (message.sender.empty() && message.recipient.empty()) {
            return false;
        }
        
        if (message.timestamp <= 0) {
            return false;
        }
        
        // Validate phone numbers
        if (!isValidPhoneNumber(message.sender) && !isValidPhoneNumber(message.recipient)) {
            return false;
        }
        
        return true;
    }

    // Save messages to OAOS message database
    bool saveMessages(const std::vector<MessageInfo>& messages) {
        try {
            if (!message_db_) {
                throw std::runtime_error("Message database not initialized");
            }
            
            // Begin transaction
            sqlite3_exec(message_db_, "BEGIN TRANSACTION", nullptr, nullptr, nullptr);
            
            const char* insert_sql = R"(
                INSERT INTO messages (
                    thread_id, sender, recipient, content, message_type,
                    timestamp, is_read, is_sent
                ) VALUES (?, ?, ?, ?, ?, ?, ?, ?)
            )";
            
            sqlite3_stmt* stmt;
            if (sqlite3_prepare_v2(message_db_, insert_sql, -1, &stmt, nullptr) != SQLITE_OK) {
                throw std::runtime_error("Failed to prepare message insert statement");
            }
            
            int saved_count = 0;
            for (const auto& message : messages) {
                if (!validateMessage(message)) {
                    continue;
                }
                
                // Bind message data
                sqlite3_bind_text(stmt, 1, message.thread_id.c_str(), -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 2, message.sender.c_str(), -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 3, message.recipient.c_str(), -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 4, message.content.c_str(), -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 5, message.message_type.c_str(), -1, SQLITE_STATIC);
                sqlite3_bind_int64(stmt, 6, message.timestamp);
                sqlite3_bind_int(stmt, 7, message.is_read ? 1 : 0);
                sqlite3_bind_int(stmt, 8, message.is_sent ? 1 : 0);
                
                if (sqlite3_step(stmt) == SQLITE_DONE) {
                    int64_t message_id = sqlite3_last_insert_rowid(message_db_);
                    
                    // Save attachments if any
                    if (!message.attachments.empty()) {
                        saveMessageAttachments(message_id, message.attachments);
                    }
                    
                    saved_count++;
                }
                
                sqlite3_reset(stmt);
            }
            
            sqlite3_finalize(stmt);
            
            // Commit transaction
            sqlite3_exec(message_db_, "COMMIT", nullptr, nullptr, nullptr);
            
            std::cout << "Saved " << saved_count << " messages to database" << std::endl;
            return true;
            
        } catch (const std::exception& e) {
            sqlite3_exec(message_db_, "ROLLBACK", nullptr, nullptr, nullptr);
            std::cerr << "Failed to save messages: " << e.what() << std::endl;
            return false;
        }
    }

    // Message thread organization
    std::map<std::string, std::vector<MessageInfo>> organizeMessagesByThread(
        const std::vector<MessageInfo>& messages) {
        
        std::map<std::string, std::vector<MessageInfo>> threads;
        
        for (const auto& message : messages) {
            std::string thread_key = generateThreadKey(message);
            threads[thread_key].push_back(message);
        }
        
        // Sort messages within each thread by timestamp
        for (auto& [thread_key, thread_messages] : threads) {
            std::sort(thread_messages.begin(), thread_messages.end(),
                [](const MessageInfo& a, const MessageInfo& b) {
                    return a.timestamp < b.timestamp;
                });
        }
        
        return threads;
    }

    // Message statistics
    struct MessageStatistics {
        int total_messages;
        int sms_count;
        int mms_count;
        int sent_count;
        int received_count;
        int thread_count;
        int64_t earliest_message;
        int64_t latest_message;
        std::map<std::string, int> contact_message_counts;
    };

    MessageStatistics getMessageStatistics(const std::vector<MessageInfo>& messages) {
        MessageStatistics stats = {};
        stats.total_messages = messages.size();
        stats.earliest_message = LLONG_MAX;
        stats.latest_message = 0;
        
        std::set<std::string> unique_threads;
        
        for (const auto& message : messages) {
            // Count by type
            if (message.message_type == "SMS") {
                stats.sms_count++;
            } else if (message.message_type == "MMS") {
                stats.mms_count++;
            }
            
            // Count by direction
            if (message.is_sent) {
                stats.sent_count++;
            } else {
                stats.received_count++;
            }
            
            // Track timestamp range
            if (message.timestamp < stats.earliest_message) {
                stats.earliest_message = message.timestamp;
            }
            if (message.timestamp > stats.latest_message) {
                stats.latest_message = message.timestamp;
            }
            
            // Count threads
            std::string thread_key = generateThreadKey(message);
            unique_threads.insert(thread_key);
            
            // Count messages per contact
            std::string contact = message.is_sent ? message.recipient : message.sender;
            stats.contact_message_counts[contact]++;
        }
        
        stats.thread_count = unique_threads.size();
        
        return stats;
    }

private:
    sqlite3* message_db_ = nullptr;

    void initializeMessageDatabase() {
        std::string db_path = "/data/system/messages.db";
        
        if (sqlite3_open(db_path.c_str(), &message_db_) != SQLITE_OK) {
            throw std::runtime_error("Failed to open messages database");
        }
        
        // Create messages table if it doesn't exist
        const char* create_table_sql = R"(
            CREATE TABLE IF NOT EXISTS messages (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                thread_id TEXT,
                sender TEXT,
                recipient TEXT,
                content TEXT,
                message_type TEXT,
                timestamp INTEGER,
                is_read INTEGER,
                is_sent INTEGER
            );
            
            CREATE TABLE IF NOT EXISTS message_attachments (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                message_id INTEGER,
                attachment_path TEXT,
                attachment_type TEXT,
                attachment_size INTEGER,
                FOREIGN KEY(message_id) REFERENCES messages(id)
            );
            
            CREATE INDEX IF NOT EXISTS idx_messages_timestamp ON messages(timestamp);
            CREATE INDEX IF NOT EXISTS idx_messages_thread ON messages(thread_id);
        )";
        
        char* error_msg = nullptr;
        if (sqlite3_exec(message_db_, create_table_sql, nullptr, nullptr, &error_msg) != SQLITE_OK) {
            std::string error = error_msg ? error_msg : "Unknown error";
            sqlite3_free(error_msg);
            throw std::runtime_error("Failed to create messages tables: " + error);
        }
    }

    std::string extractSmsDatabase(const std::string& backup_path) {
        // TODO: Implement Android backup SMS database extraction
        // This would involve parsing the Android backup format and extracting the SMS database
        return "";
    }

    std::vector<MessageInfo> parseAndroidSmsDatabase(const std::string& db_path) {
        std::vector<MessageInfo> messages;
        
        try {
            sqlite3* android_db;
            if (sqlite3_open(db_path.c_str(), &android_db) != SQLITE_OK) {
                throw std::runtime_error("Failed to open Android SMS database");
            }
            
            const char* query_sql = R"(
                SELECT _id, thread_id, address, body, type, date, read
                FROM sms
                ORDER BY date ASC
            )";
            
            sqlite3_stmt* stmt;
            if (sqlite3_prepare_v2(android_db, query_sql, -1, &stmt, nullptr) == SQLITE_OK) {
                while (sqlite3_step(stmt) == SQLITE_ROW) {
                    MessageInfo message;
                    
                    message.id = std::to_string(sqlite3_column_int64(stmt, 0));
                    message.thread_id = std::to_string(sqlite3_column_int64(stmt, 1));
                    
                    const char* address = (const char*)sqlite3_column_text(stmt, 2);
                    const char* body = (const char*)sqlite3_column_text(stmt, 3);
                    int type = sqlite3_column_int(stmt, 4);
                    int64_t date = sqlite3_column_int64(stmt, 5);
                    int read = sqlite3_column_int(stmt, 6);
                    
                    if (address) {
                        if (type == 1) { // Received message
                            message.sender = address;
                            message.recipient = ""; // Current user
                            message.is_sent = false;
                        } else if (type == 2) { // Sent message
                            message.sender = ""; // Current user
                            message.recipient = address;
                            message.is_sent = true;
                        }
                    }
                    
                    if (body) {
                        message.content = body;
                    }
                    
                    message.message_type = "SMS";
                    message.timestamp = date;
                    message.is_read = (read == 1);
                    
                    if (validateMessage(message)) {
                        messages.push_back(message);
                    }
                }
                sqlite3_finalize(stmt);
            }
            
            sqlite3_close(android_db);
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to parse Android SMS database: " << e.what() << std::endl;
        }
        
        return messages;
    }

    std::string findGoogleMessagesData(const std::string& takeout_path) {
        try {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(takeout_path)) {
                if (entry.is_directory()) {
                    std::string dirname = entry.path().filename().string();
                    if (dirname.find("Messages") != std::string::npos ||
                        dirname.find("messages") != std::string::npos) {
                        return entry.path().string();
                    }
                }
            }
        } catch (const std::exception& e) {
            std::cerr << "Failed to find Google messages data: " << e.what() << std::endl;
        }
        
        return "";
    }

    std::vector<MessageInfo> parseGoogleMessagesData(const std::string& messages_path) {
        std::vector<MessageInfo> messages;
        
        try {
            // Look for JSON files in the messages directory
            for (const auto& entry : std::filesystem::directory_iterator(messages_path)) {
                if (entry.is_regular_file() && entry.path().extension() == ".json") {
                    auto file_messages = importFromJSON(entry.path().string());
                    messages.insert(messages.end(), file_messages.begin(), file_messages.end());
                }
            }
        } catch (const std::exception& e) {
            std::cerr << "Failed to parse Google messages data: " << e.what() << std::endl;
        }
        
        return messages;
    }

    std::vector<MessageInfo> parseXmlMessages(const std::string& xml_path) {
        std::vector<MessageInfo> messages;
        
        // TODO: Implement XML parsing for SMS Backup & Restore format
        // This would involve parsing XML elements for SMS and MMS messages
        
        return messages;
    }

    MessageInfo parseJsonMessage(const Json::Value& message_json) {
        MessageInfo message;
        
        if (message_json.isMember("id")) {
            message.id = message_json["id"].asString();
        }
        
        if (message_json.isMember("thread_id")) {
            message.thread_id = message_json["thread_id"].asString();
        }
        
        if (message_json.isMember("sender")) {
            message.sender = message_json["sender"].asString();
        }
        
        if (message_json.isMember("recipient")) {
            message.recipient = message_json["recipient"].asString();
        }
        
        if (message_json.isMember("content") || message_json.isMember("body")) {
            message.content = message_json.isMember("content") ? 
                             message_json["content"].asString() : 
                             message_json["body"].asString();
        }
        
        if (message_json.isMember("type")) {
            message.message_type = message_json["type"].asString();
        } else {
            message.message_type = "SMS";
        }
        
        if (message_json.isMember("timestamp") || message_json.isMember("date")) {
            message.timestamp = message_json.isMember("timestamp") ? 
                               message_json["timestamp"].asInt64() : 
                               message_json["date"].asInt64();
        }
        
        if (message_json.isMember("is_read")) {
            message.is_read = message_json["is_read"].asBool();
        }
        
        if (message_json.isMember("is_sent")) {
            message.is_sent = message_json["is_sent"].asBool();
        }
        
        if (message_json.isMember("attachments") && message_json["attachments"].isArray()) {
            for (const auto& attachment : message_json["attachments"]) {
                message.attachments.push_back(attachment.asString());
            }
        }
        
        return message;
    }

    std::string generateMessageKey(const MessageInfo& message) {
        return message.sender + "|" + message.recipient + "|" + 
               std::to_string(message.timestamp) + "|" + message.content.substr(0, 50);
    }

    std::string generateThreadKey(const MessageInfo& message) {
        std::vector<std::string> participants = {message.sender, message.recipient};
        std::sort(participants.begin(), participants.end());
        return participants[0] + "|" + participants[1];
    }

    bool isValidPhoneNumber(const std::string& phone) {
        if (phone.empty()) return true; // Allow empty for current user
        
        // Basic phone number validation
        std::regex phone_regex(R"(^[\+]?[0-9\-\(\)\s]{7,20}$)");
        return std::regex_match(phone, phone_regex);
    }

    void saveMessageAttachments(int64_t message_id, const std::vector<std::string>& attachments) {
        const char* insert_sql = R"(
            INSERT INTO message_attachments (message_id, attachment_path, attachment_type, attachment_size) 
            VALUES (?, ?, ?, ?)
        )";
        
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(message_db_, insert_sql, -1, &stmt, nullptr) == SQLITE_OK) {
            for (const auto& attachment : attachments) {
                sqlite3_bind_int64(stmt, 1, message_id);
                sqlite3_bind_text(stmt, 2, attachment.c_str(), -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 3, "unknown", -1, SQLITE_STATIC);
                sqlite3_bind_int64(stmt, 4, 0);
                
                sqlite3_step(stmt);
                sqlite3_reset(stmt);
            }
            sqlite3_finalize(stmt);
        }
    }
};

} // namespace migration
} // namespace oaos