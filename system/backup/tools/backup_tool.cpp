#include "oaos/backup.h"
#include <iostream>
#include <string>
#include <vector>
#include <map>

using namespace oaos::backup;

void printUsage() {
    std::cout << "Usage: backup_tool <command> [options]\n";
    std::cout << "\nCommands:\n";
    std::cout << "  create    Create a new backup\n";
    std::cout << "  list      List available backups\n";
    std::cout << "  verify    Verify backup integrity\n";
    std::cout << "  delete    Delete a backup\n";
    std::cout << "  info      Show backup information\n";
    std::cout << "\nOptions:\n";
    std::cout << "  --backup-path <path>     Backup storage path (default: /data/backups)\n";
    std::cout << "  --backup-id <id>         Backup ID for operations\n";
    std::cout << "  --encrypt                Enable encryption\n";
    std::cout << "  --key <key>              Encryption key\n";
    std::cout << "  --incremental            Enable incremental backup\n";
    std::cout << "  --include <path>         Include path in backup\n";
    std::cout << "  --exclude <pattern>      Exclude pattern from backup\n";
    std::cout << "  --no-system              Exclude system data\n";
    std::cout << "  --no-user                Exclude user data\n";
    std::cout << "  --no-apps                Exclude app data\n";
}

void progressCallback(const std::string& operation, uint64_t current, uint64_t total) {
    if (total > 0) {
        double percentage = (static_cast<double>(current) / total) * 100.0;
        std::cout << "\r" << operation << ": " << static_cast<int>(percentage) << "% (" 
                  << current << "/" << total << ")" << std::flush;
    } else {
        std::cout << "\r" << operation << ": " << current << std::flush;
    }
}

void logCallback(const std::string& level, const std::string& message) {
    std::cout << "\n[" << level << "] " << message << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage();
        return 1;
    }
    
    std::string command = argv[1];
    std::string backup_path = "/data/backups";
    std::string backup_id;
    std::string encryption_key;
    bool encrypt = false;
    bool incremental = true;
    std::vector<std::string> include_paths;
    std::vector<std::string> exclude_patterns;
    bool include_system = true;
    bool include_user = true;
    bool include_apps = true;
    
    // Parse command line arguments
    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "--backup-path" && i + 1 < argc) {
            backup_path = argv[++i];
        } else if (arg == "--backup-id" && i + 1 < argc) {
            backup_id = argv[++i];
        } else if (arg == "--key" && i + 1 < argc) {
            encryption_key = argv[++i];
            encrypt = true;
        } else if (arg == "--encrypt") {
            encrypt = true;
        } else if (arg == "--incremental") {
            incremental = true;
        } else if (arg == "--include" && i + 1 < argc) {
            include_paths.push_back(argv[++i]);
        } else if (arg == "--exclude" && i + 1 < argc) {
            exclude_patterns.push_back(argv[++i]);
        } else if (arg == "--no-system") {
            include_system = false;
        } else if (arg == "--no-user") {
            include_user = false;
        } else if (arg == "--no-apps") {
            include_apps = false;
        }
    }
    
    // Initialize backup manager
    BackupManager manager;
    if (!manager.initialize(backup_path)) {
        std::cerr << "Failed to initialize backup manager" << std::endl;
        return 1;
    }
    
    try {
        if (command == "create") {
            BackupOptions options;
            options.encrypt = encrypt;
            options.encryption_key = encryption_key;
            options.incremental = incremental;
            options.include_paths = include_paths;
            options.exclude_patterns = exclude_patterns;
            options.include_system_data = include_system;
            options.include_user_data = include_user;
            options.include_app_data = include_apps;
            
            std::cout << "Creating backup..." << std::endl;
            std::string new_backup_id = manager.createBackup(options, progressCallback, logCallback);
            
            if (!new_backup_id.empty()) {
                std::cout << "\nBackup created successfully: " << new_backup_id << std::endl;
            } else {
                std::cerr << "\nFailed to create backup" << std::endl;
                return 1;
            }
            
        } else if (command == "list") {
            std::cout << "Available backups:" << std::endl;
            auto backups = manager.listBackups();
            
            if (backups.empty()) {
                std::cout << "No backups found" << std::endl;
            } else {
                std::cout << std::left << std::setw(30) << "Backup ID" 
                          << std::setw(20) << "Timestamp" 
                          << std::setw(15) << "Size (MB)" 
                          << std::setw(10) << "Encrypted" 
                          << std::setw(12) << "Incremental" << std::endl;
                std::cout << std::string(87, '-') << std::endl;
                
                for (const auto& backup : backups) {
                    auto time_t = std::chrono::system_clock::to_time_t(backup.timestamp);
                    std::cout << std::left << std::setw(30) << backup.backup_id
                              << std::setw(20) << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S")
                              << std::setw(15) << (backup.size_bytes / (1024 * 1024))
                              << std::setw(10) << (backup.encrypted ? "Yes" : "No")
                              << std::setw(12) << (backup.incremental ? "Yes" : "No") << std::endl;
                }
            }
            
        } else if (command == "verify") {
            if (backup_id.empty()) {
                std::cerr << "Backup ID required for verify command" << std::endl;
                return 1;
            }
            
            std::cout << "Verifying backup: " << backup_id << std::endl;
            bool verified = manager.verifyBackup(backup_id, logCallback);
            
            if (verified) {
                std::cout << "Backup verification successful" << std::endl;
            } else {
                std::cerr << "Backup verification failed" << std::endl;
                return 1;
            }
            
        } else if (command == "delete") {
            if (backup_id.empty()) {
                std::cerr << "Backup ID required for delete command" << std::endl;
                return 1;
            }
            
            std::cout << "Deleting backup: " << backup_id << std::endl;
            bool deleted = manager.deleteBackup(backup_id);
            
            if (deleted) {
                std::cout << "Backup deleted successfully" << std::endl;
            } else {
                std::cerr << "Failed to delete backup" << std::endl;
                return 1;
            }
            
        } else if (command == "info") {
            if (backup_id.empty()) {
                std::cerr << "Backup ID required for info command" << std::endl;
                return 1;
            }
            
            auto metadata = manager.getBackupMetadata(backup_id);
            if (metadata.backup_id.empty()) {
                std::cerr << "Backup not found: " << backup_id << std::endl;
                return 1;
            }
            
            auto time_t = std::chrono::system_clock::to_time_t(metadata.timestamp);
            std::cout << "Backup Information:" << std::endl;
            std::cout << "  ID: " << metadata.backup_id << std::endl;
            std::cout << "  Name: " << metadata.name << std::endl;
            std::cout << "  Timestamp: " << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S") << std::endl;
            std::cout << "  Size: " << (metadata.size_bytes / (1024 * 1024)) << " MB" << std::endl;
            std::cout << "  Compressed Size: " << (metadata.compressed_size_bytes / (1024 * 1024)) << " MB" << std::endl;
            std::cout << "  Encrypted: " << (metadata.encrypted ? "Yes" : "No") << std::endl;
            std::cout << "  Incremental: " << (metadata.incremental ? "Yes" : "No") << std::endl;
            if (!metadata.parent_backup_id.empty()) {
                std::cout << "  Parent Backup: " << metadata.parent_backup_id << std::endl;
            }
            std::cout << "  Checksum: " << metadata.checksum << std::endl;
            
        } else {
            std::cerr << "Unknown command: " << command << std::endl;
            printUsage();
            return 1;
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    manager.shutdown();
    return 0;
}