#include "contact_importer.h"
#include "oaos/migration_tools.h"
#include "oaos/privacy.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <regex>
#include <sqlite3.h>

namespace oaos {
namespace migration {

class ContactImporter {
public:
    ContactImporter() = default;

    bool initialize() {
        try {
            // Initialize contact database connection
            initializeContactDatabase();
            return true;
        } catch (const std::exception& e) {
            std::cerr << "Failed to initialize contact importer: " << e.what() << std::endl;
            return false;
        }
    }

    void shutdown() {
        if (contact_db_) {
            sqlite3_close(contact_db_);
            contact_db_ = nullptr;
        }
    }

    // Import contacts from various sources
    std::vector<ContactInfo> importFromVCard(const std::string& vcard_path) {
        std::vector<ContactInfo> contacts;
        
        try {
            std::ifstream file(vcard_path);
            if (!file.is_open()) {
                throw std::runtime_error("Cannot open vCard file: " + vcard_path);
            }
            
            std::string line;
            ContactInfo current_contact;
            bool in_contact = false;
            
            while (std::getline(file, line)) {
                // Remove carriage return if present
                if (!line.empty() && line.back() == '\r') {
                    line.pop_back();
                }
                
                if (line == "BEGIN:VCARD") {
                    current_contact = ContactInfo{};
                    in_contact = true;
                } else if (line == "END:VCARD" && in_contact) {
                    if (!current_contact.display_name.empty()) {
                        contacts.push_back(current_contact);
                    }
                    in_contact = false;
                } else if (in_contact) {
                    parseVCardLine(line, current_contact);
                }
            }
            
            std::cout << "Imported " << contacts.size() << " contacts from vCard file" << std::endl;
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to import vCard: " << e.what() << std::endl;
        }
        
        return contacts;
    }

    std::vector<ContactInfo> importFromAndroidBackup(const std::string& backup_path) {
        std::vector<ContactInfo> contacts;
        
        try {
            // Extract contacts from Android backup
            std::string contacts_db_path = extractContactsDatabase(backup_path);
            if (contacts_db_path.empty()) {
                throw std::runtime_error("No contacts database found in backup");
            }
            
            contacts = parseAndroidContactsDatabase(contacts_db_path);
            
            std::cout << "Imported " << contacts.size() << " contacts from Android backup" << std::endl;
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to import from Android backup: " << e.what() << std::endl;
        }
        
        return contacts;
    }

    std::vector<ContactInfo> importFromGoogleContacts(const std::string& google_data_path) {
        std::vector<ContactInfo> contacts;
        
        try {
            // Look for Google Contacts export files
            std::string contacts_file = findGoogleContactsFile(google_data_path);
            if (contacts_file.empty()) {
                throw std::runtime_error("No Google Contacts file found");
            }
            
            // Google Contacts are typically exported as vCard
            if (contacts_file.ends_with(".vcf")) {
                contacts = importFromVCard(contacts_file);
            } else if (contacts_file.ends_with(".csv")) {
                contacts = importFromCSV(contacts_file);
            }
            
            std::cout << "Imported " << contacts.size() << " contacts from Google data" << std::endl;
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to import Google contacts: " << e.what() << std::endl;
        }
        
        return contacts;
    }

    // Contact validation and deduplication
    std::vector<ContactInfo> deduplicateContacts(const std::vector<ContactInfo>& contacts) {
        std::vector<ContactInfo> deduplicated;
        std::map<std::string, ContactInfo> contact_map;
        
        for (const auto& contact : contacts) {
            std::string key = generateContactKey(contact);
            
            auto it = contact_map.find(key);
            if (it == contact_map.end()) {
                contact_map[key] = contact;
            } else {
                // Merge duplicate contacts
                ContactInfo merged = mergeContacts(it->second, contact);
                contact_map[key] = merged;
            }
        }
        
        for (const auto& [key, contact] : contact_map) {
            deduplicated.push_back(contact);
        }
        
        std::cout << "Deduplicated " << contacts.size() << " contacts to " 
                  << deduplicated.size() << " unique contacts" << std::endl;
        
        return deduplicated;
    }

    bool validateContact(const ContactInfo& contact) {
        // Basic validation
        if (contact.display_name.empty() && 
            contact.given_name.empty() && 
            contact.family_name.empty()) {
            return false;
        }
        
        if (contact.phone_numbers.empty() && contact.email_addresses.empty()) {
            return false;
        }
        
        // Validate phone numbers
        for (const auto& phone : contact.phone_numbers) {
            if (!isValidPhoneNumber(phone)) {
                return false;
            }
        }
        
        // Validate email addresses
        for (const auto& email : contact.email_addresses) {
            if (!isValidEmailAddress(email)) {
                return false;
            }
        }
        
        return true;
    }

    // Save contacts to OAOS contact database
    bool saveContacts(const std::vector<ContactInfo>& contacts) {
        try {
            if (!contact_db_) {
                throw std::runtime_error("Contact database not initialized");
            }
            
            // Begin transaction
            sqlite3_exec(contact_db_, "BEGIN TRANSACTION", nullptr, nullptr, nullptr);
            
            const char* insert_sql = R"(
                INSERT INTO contacts (
                    display_name, given_name, family_name, organization,
                    photo_path, created_time, modified_time
                ) VALUES (?, ?, ?, ?, ?, ?, ?)
            )";
            
            sqlite3_stmt* stmt;
            if (sqlite3_prepare_v2(contact_db_, insert_sql, -1, &stmt, nullptr) != SQLITE_OK) {
                throw std::runtime_error("Failed to prepare contact insert statement");
            }
            
            int saved_count = 0;
            for (const auto& contact : contacts) {
                if (!validateContact(contact)) {
                    continue;
                }
                
                // Bind contact data
                sqlite3_bind_text(stmt, 1, contact.display_name.c_str(), -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 2, contact.given_name.c_str(), -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 3, contact.family_name.c_str(), -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 4, contact.organization.c_str(), -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 5, contact.photo_path.c_str(), -1, SQLITE_STATIC);
                sqlite3_bind_int64(stmt, 6, contact.created_time);
                sqlite3_bind_int64(stmt, 7, contact.modified_time);
                
                if (sqlite3_step(stmt) == SQLITE_DONE) {
                    int64_t contact_id = sqlite3_last_insert_rowid(contact_db_);
                    
                    // Save phone numbers and email addresses
                    saveContactPhones(contact_id, contact.phone_numbers);
                    saveContactEmails(contact_id, contact.email_addresses);
                    
                    saved_count++;
                }
                
                sqlite3_reset(stmt);
            }
            
            sqlite3_finalize(stmt);
            
            // Commit transaction
            sqlite3_exec(contact_db_, "COMMIT", nullptr, nullptr, nullptr);
            
            std::cout << "Saved " << saved_count << " contacts to database" << std::endl;
            return true;
            
        } catch (const std::exception& e) {
            sqlite3_exec(contact_db_, "ROLLBACK", nullptr, nullptr, nullptr);
            std::cerr << "Failed to save contacts: " << e.what() << std::endl;
            return false;
        }
    }

private:
    sqlite3* contact_db_ = nullptr;

    void initializeContactDatabase() {
        std::string db_path = "/data/system/contacts.db";
        
        if (sqlite3_open(db_path.c_str(), &contact_db_) != SQLITE_OK) {
            throw std::runtime_error("Failed to open contacts database");
        }
        
        // Create contacts table if it doesn't exist
        const char* create_table_sql = R"(
            CREATE TABLE IF NOT EXISTS contacts (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                display_name TEXT,
                given_name TEXT,
                family_name TEXT,
                organization TEXT,
                photo_path TEXT,
                created_time INTEGER,
                modified_time INTEGER
            );
            
            CREATE TABLE IF NOT EXISTS contact_phones (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                contact_id INTEGER,
                phone_number TEXT,
                phone_type TEXT,
                FOREIGN KEY(contact_id) REFERENCES contacts(id)
            );
            
            CREATE TABLE IF NOT EXISTS contact_emails (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                contact_id INTEGER,
                email_address TEXT,
                email_type TEXT,
                FOREIGN KEY(contact_id) REFERENCES contacts(id)
            );
        )";
        
        char* error_msg = nullptr;
        if (sqlite3_exec(contact_db_, create_table_sql, nullptr, nullptr, &error_msg) != SQLITE_OK) {
            std::string error = error_msg ? error_msg : "Unknown error";
            sqlite3_free(error_msg);
            throw std::runtime_error("Failed to create contacts tables: " + error);
        }
    }

    void parseVCardLine(const std::string& line, ContactInfo& contact) {
        size_t colon_pos = line.find(':');
        if (colon_pos == std::string::npos) {
            return;
        }
        
        std::string property = line.substr(0, colon_pos);
        std::string value = line.substr(colon_pos + 1);
        
        // Parse property parameters
        size_t semicolon_pos = property.find(';');
        std::string prop_name = (semicolon_pos != std::string::npos) ? 
                               property.substr(0, semicolon_pos) : property;
        
        if (prop_name == "FN") {
            contact.display_name = value;
        } else if (prop_name == "N") {
            parseStructuredName(value, contact);
        } else if (prop_name == "TEL") {
            contact.phone_numbers.push_back(cleanPhoneNumber(value));
        } else if (prop_name == "EMAIL") {
            contact.email_addresses.push_back(value);
        } else if (prop_name == "ORG") {
            contact.organization = value;
        } else if (prop_name == "PHOTO") {
            // Handle photo data (base64 encoded or URL)
            if (value.starts_with("http")) {
                contact.photo_path = value;
            }
        }
    }

    void parseStructuredName(const std::string& value, ContactInfo& contact) {
        // N property format: Family;Given;Additional;Prefix;Suffix
        std::vector<std::string> parts;
        std::stringstream ss(value);
        std::string part;
        
        while (std::getline(ss, part, ';')) {
            parts.push_back(part);
        }
        
        if (parts.size() >= 1) contact.family_name = parts[0];
        if (parts.size() >= 2) contact.given_name = parts[1];
        
        // Generate display name if not already set
        if (contact.display_name.empty()) {
            contact.display_name = contact.given_name;
            if (!contact.family_name.empty()) {
                if (!contact.display_name.empty()) {
                    contact.display_name += " ";
                }
                contact.display_name += contact.family_name;
            }
        }
    }

    std::string cleanPhoneNumber(const std::string& phone) {
        std::string cleaned;
        for (char c : phone) {
            if (std::isdigit(c) || c == '+' || c == '-' || c == '(' || c == ')' || c == ' ') {
                cleaned += c;
            }
        }
        return cleaned;
    }

    std::vector<ContactInfo> importFromCSV(const std::string& csv_path) {
        std::vector<ContactInfo> contacts;
        
        try {
            std::ifstream file(csv_path);
            if (!file.is_open()) {
                throw std::runtime_error("Cannot open CSV file: " + csv_path);
            }
            
            std::string line;
            std::vector<std::string> headers;
            bool first_line = true;
            
            while (std::getline(file, line)) {
                if (first_line) {
                    headers = parseCSVLine(line);
                    first_line = false;
                    continue;
                }
                
                std::vector<std::string> values = parseCSVLine(line);
                if (values.size() != headers.size()) {
                    continue;
                }
                
                ContactInfo contact = parseCSVContact(headers, values);
                if (validateContact(contact)) {
                    contacts.push_back(contact);
                }
            }
            
        } catch (const std::exception& e) {
            std::cerr << "Failed to import CSV: " << e.what() << std::endl;
        }
        
        return contacts;
    }

    std::vector<std::string> parseCSVLine(const std::string& line) {
        std::vector<std::string> values;
        std::stringstream ss(line);
        std::string value;
        
        while (std::getline(ss, value, ',')) {
            // Remove quotes if present
            if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
                value = value.substr(1, value.size() - 2);
            }
            values.push_back(value);
        }
        
        return values;
    }

    ContactInfo parseCSVContact(const std::vector<std::string>& headers, 
                               const std::vector<std::string>& values) {
        ContactInfo contact;
        
        for (size_t i = 0; i < headers.size() && i < values.size(); ++i) {
            const std::string& header = headers[i];
            const std::string& value = values[i];
            
            if (value.empty()) continue;
            
            if (header == "Name" || header == "Full Name") {
                contact.display_name = value;
            } else if (header == "Given Name" || header == "First Name") {
                contact.given_name = value;
            } else if (header == "Family Name" || header == "Last Name") {
                contact.family_name = value;
            } else if (header.find("Phone") != std::string::npos) {
                contact.phone_numbers.push_back(cleanPhoneNumber(value));
            } else if (header.find("Email") != std::string::npos) {
                contact.email_addresses.push_back(value);
            } else if (header == "Organization" || header == "Company") {
                contact.organization = value;
            }
        }
        
        return contact;
    }

    std::string extractContactsDatabase(const std::string& backup_path) {
        // TODO: Implement Android backup extraction
        // This would involve parsing the Android backup format and extracting the contacts database
        return "";
    }

    std::vector<ContactInfo> parseAndroidContactsDatabase(const std::string& db_path) {
        std::vector<ContactInfo> contacts;
        
        // TODO: Implement Android contacts database parsing
        // This would involve opening the SQLite database and parsing the Android contacts schema
        
        return contacts;
    }

    std::string findGoogleContactsFile(const std::string& google_data_path) {
        try {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(google_data_path)) {
                if (entry.is_regular_file()) {
                    std::string filename = entry.path().filename().string();
                    if (filename.find("contacts") != std::string::npos &&
                        (filename.ends_with(".vcf") || filename.ends_with(".csv"))) {
                        return entry.path().string();
                    }
                }
            }
        } catch (const std::exception& e) {
            std::cerr << "Failed to find Google contacts file: " << e.what() << std::endl;
        }
        
        return "";
    }

    std::string generateContactKey(const ContactInfo& contact) {
        std::string key = contact.display_name;
        if (!contact.phone_numbers.empty()) {
            key += "|" + contact.phone_numbers[0];
        }
        if (!contact.email_addresses.empty()) {
            key += "|" + contact.email_addresses[0];
        }
        return key;
    }

    ContactInfo mergeContacts(const ContactInfo& contact1, const ContactInfo& contact2) {
        ContactInfo merged = contact1;
        
        // Merge phone numbers
        for (const auto& phone : contact2.phone_numbers) {
            if (std::find(merged.phone_numbers.begin(), merged.phone_numbers.end(), phone) 
                == merged.phone_numbers.end()) {
                merged.phone_numbers.push_back(phone);
            }
        }
        
        // Merge email addresses
        for (const auto& email : contact2.email_addresses) {
            if (std::find(merged.email_addresses.begin(), merged.email_addresses.end(), email) 
                == merged.email_addresses.end()) {
                merged.email_addresses.push_back(email);
            }
        }
        
        // Use more complete information
        if (merged.organization.empty() && !contact2.organization.empty()) {
            merged.organization = contact2.organization;
        }
        
        if (merged.photo_path.empty() && !contact2.photo_path.empty()) {
            merged.photo_path = contact2.photo_path;
        }
        
        return merged;
    }

    bool isValidPhoneNumber(const std::string& phone) {
        if (phone.empty()) return false;
        
        // Basic phone number validation
        std::regex phone_regex(R"(^[\+]?[0-9\-\(\)\s]{7,20}$)");
        return std::regex_match(phone, phone_regex);
    }

    bool isValidEmailAddress(const std::string& email) {
        if (email.empty()) return false;
        
        // Basic email validation
        std::regex email_regex(R"(^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)");
        return std::regex_match(email, email_regex);
    }

    void saveContactPhones(int64_t contact_id, const std::vector<std::string>& phones) {
        const char* insert_sql = "INSERT INTO contact_phones (contact_id, phone_number, phone_type) VALUES (?, ?, ?)";
        
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(contact_db_, insert_sql, -1, &stmt, nullptr) == SQLITE_OK) {
            for (const auto& phone : phones) {
                sqlite3_bind_int64(stmt, 1, contact_id);
                sqlite3_bind_text(stmt, 2, phone.c_str(), -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 3, "mobile", -1, SQLITE_STATIC);
                
                sqlite3_step(stmt);
                sqlite3_reset(stmt);
            }
            sqlite3_finalize(stmt);
        }
    }

    void saveContactEmails(int64_t contact_id, const std::vector<std::string>& emails) {
        const char* insert_sql = "INSERT INTO contact_emails (contact_id, email_address, email_type) VALUES (?, ?, ?)";
        
        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(contact_db_, insert_sql, -1, &stmt, nullptr) == SQLITE_OK) {
            for (const auto& email : emails) {
                sqlite3_bind_int64(stmt, 1, contact_id);
                sqlite3_bind_text(stmt, 2, email.c_str(), -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 3, "personal", -1, SQLITE_STATIC);
                
                sqlite3_step(stmt);
                sqlite3_reset(stmt);
            }
            sqlite3_finalize(stmt);
        }
    }
};

} // namespace migration
} // namespace oaos