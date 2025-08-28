#include "oaos/backup.h"
#include <iostream>
#include <string>
#include <vector>

using namespace oaos::backup;

void printUsage() {
    std::cout << "Usage: restore_tool <backup_id> [options]\n";
    std::cout << "\nOptions:\n";
    std::cout << "  --backup-path <path>     Backup storage path (default: /data/backups)\n";
    std::cout << "  --target <path>          Target path for restore (default: original locations)\n";
    std::cout << "  --key <key>              Encryption key for encrypted backups\n";
    std::cout << "  --selective <path>       Only restore files matching this path\n";
    std::cout << "  --no-verify              Skip integrity verification\n";
    std::cout << "  --no-permissions         Don't restore file permissions\n";
    std::cout << "  --dry-run                Show what would be restored without actually doing it\n";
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
    
    std::string backup_id = argv[1];
    std::string backup_path = "/data/backups";
    std::string target_path;
    std::string encryption_key;
    std::vector<std::string> selective_paths;
    bool verify_integrity = true;
    bool restore_permissions = true;
    bool dry_run = false;
    
    // Parse command line arguments
    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "--backup-path" && i + 1 < argc) {
            backup_path = argv[++i];
        } else if (arg == "--target" && i + 1 < argc) {
            target_path = argv[++i];
        } else if (arg == "--key" && i + 1 < argc) {
            encryption_key = argv[++i];
        } else if (arg == "--selective" && i + 1 < argc) {
            selective_paths.push_back(argv[++i]);
        } else if (arg == "--no-verify") {
            verify_integrity = false;
        } else if (arg == "--no-permissions") {
            restore_permissions = false;
        } else if (arg == "--dry-run") {
            dry_run = true;
        }
    }
    
    // Initialize backup manager
    BackupManager manager;
    if (!manager.initialize(backup_path)) {
        std::cerr << "Failed to initialize backup manager" << std::endl;
        return 1;
    }
    
    try {
        // Get backup metadata
        auto metadata = manager.getBackupMetadata(backup_id);
        if (metadata.backup_id.empty()) {
            std::cerr << "Backup not found: " << backup_id << std::endl;
            return 1;
        }
        
        // Show backup information
        auto time_t = std::chrono::system_clock::to_time_t(metadata.timestamp);
        std::cout << "Restoring backup:" << std::endl;
        std::cout << "  ID: " << metadata.backup_id << std::endl;
        std::cout << "  Timestamp: " << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S") << std::endl;
        std::cout << "  Size: " << (metadata.size_bytes / (1024 * 1024)) << " MB" << std::endl;
        std::cout << "  Encrypted: " << (metadata.encrypted ? "Yes" : "No") << std::endl;
        std::cout << "  Incremental: " << (metadata.incremental ? "Yes" : "No") << std::endl;
        
        if (dry_run) {
            std::cout << "  DRY RUN MODE - No files will be actually restored" << std::endl;
        }
        
        if (!target_path.empty()) {
            std::cout << "  Target Path: " << target_path << std::endl;
        }
        
        if (!selective_paths.empty()) {
            std::cout << "  Selective Paths:" << std::endl;
            for (const auto& path : selective_paths) {
                std::cout << "    " << path << std::endl;
            }
        }
        
        std::cout << std::endl;
        
        // Check if encryption key is needed
        if (metadata.encrypted && encryption_key.empty()) {
            std::cout << "Enter encryption key: ";
            std::getline(std::cin, encryption_key);
            
            if (encryption_key.empty()) {
                std::cerr << "Encryption key required for encrypted backup" << std::endl;
                return 1;
            }
        }
        
        // Prepare restore options
        RestoreOptions options;
        options.encryption_key = encryption_key;
        options.target_path = target_path;
        options.verify_integrity = verify_integrity;
        options.restore_permissions = restore_permissions;
        options.selective_paths = selective_paths;
        options.dry_run = dry_run;
        
        // Perform restore
        std::cout << "Starting restore..." << std::endl;
        bool success = manager.restoreBackup(backup_id, options, progressCallback, logCallback);
        
        if (success) {
            std::cout << "\nRestore completed successfully" << std::endl;
        } else {
            std::cerr << "\nRestore failed" << std::endl;
            return 1;
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    manager.shutdown();
    return 0;
}