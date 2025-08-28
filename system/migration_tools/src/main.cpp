#include "oaos/migration_tools.h"
#include <iostream>
#include <memory>
#include <signal.h>

using namespace oaos::migration;

// Global app instance for signal handling
std::unique_ptr<MigrationApp> g_app;

void signalHandler(int signal) {
    std::cout << "\nReceived signal " << signal << ", shutting down..." << std::endl;
    if (g_app) {
        g_app->shutdown();
    }
    exit(0);
}

void printUsage(const char* program_name) {
    std::cout << "OAOS Android Migration Tools\n";
    std::cout << "Usage: " << program_name << " [options]\n\n";
    std::cout << "Options:\n";
    std::cout << "  --wizard                 Launch migration setup wizard\n";
    std::cout << "  --source <path>          Source path for migration data\n";
    std::cout << "  --type <type>            Migration source type (backup|usb|wifi|takeout|manual)\n";
    std::cout << "  --data <types>           Data types to migrate (contacts,messages,photos,videos,audio,documents,apps,settings)\n";
    std::cout << "  --encrypt                Encrypt data during transfer\n";
    std::cout << "  --verify                 Verify data integrity\n";
    std::cout << "  --help                   Show this help message\n\n";
    std::cout << "Examples:\n";
    std::cout << "  " << program_name << " --wizard\n";
    std::cout << "  " << program_name << " --source /path/to/backup.ab --type backup --data contacts,messages\n";
    std::cout << "  " << program_name << " --source /path/to/takeout --type takeout --data all --encrypt\n";
}

MigrationSource parseSourceType(const std::string& type) {
    if (type == "backup") return MigrationSource::ANDROID_BACKUP;
    if (type == "usb") return MigrationSource::ANDROID_DEVICE_USB;
    if (type == "wifi") return MigrationSource::ANDROID_DEVICE_WIFI;
    if (type == "takeout") return MigrationSource::GOOGLE_TAKEOUT;
    if (type == "manual") return MigrationSource::MANUAL_IMPORT;
    return MigrationSource::ANDROID_BACKUP;
}

std::vector<MigrationDataType> parseDataTypes(const std::string& types) {
    std::vector<MigrationDataType> data_types;
    
    if (types == "all") {
        return {
            MigrationDataType::CONTACTS,
            MigrationDataType::MESSAGES,
            MigrationDataType::PHOTOS,
            MigrationDataType::VIDEOS,
            MigrationDataType::AUDIO,
            MigrationDataType::DOCUMENTS,
            MigrationDataType::APP_DATA,
            MigrationDataType::SETTINGS
        };
    }
    
    std::stringstream ss(types);
    std::string type;
    
    while (std::getline(ss, type, ',')) {
        if (type == "contacts") data_types.push_back(MigrationDataType::CONTACTS);
        else if (type == "messages") data_types.push_back(MigrationDataType::MESSAGES);
        else if (type == "photos") data_types.push_back(MigrationDataType::PHOTOS);
        else if (type == "videos") data_types.push_back(MigrationDataType::VIDEOS);
        else if (type == "audio") data_types.push_back(MigrationDataType::AUDIO);
        else if (type == "documents") data_types.push_back(MigrationDataType::DOCUMENTS);
        else if (type == "apps") data_types.push_back(MigrationDataType::APP_DATA);
        else if (type == "settings") data_types.push_back(MigrationDataType::SETTINGS);
    }
    
    return data_types;
}

void showProgress(const MigrationProgress& progress) {
    std::cout << "\r[" << static_cast<int>(progress.percentage) << "%] ";
    std::cout << "Migrating " << static_cast<int>(progress.data_type) << ": ";
    std::cout << progress.current_item;
    std::cout << " (" << progress.items_processed << "/" << progress.total_items << ")";
    std::cout.flush();
    
    if (progress.completed) {
        std::cout << std::endl;
        if (!progress.error_message.empty()) {
            std::cout << "Error: " << progress.error_message << std::endl;
        }
    }
}

int runMigrationWizard() {
    std::cout << "Starting OAOS Migration Wizard..." << std::endl;
    
    // TODO: Implement interactive migration wizard
    std::cout << "Migration wizard not yet implemented. Use command line options instead." << std::endl;
    
    return 0;
}

int runCommandLineMigration(const MigrationConfig& config) {
    try {
        auto migration_manager = g_app->getMigrationManager();
        
        // Validate migration source
        if (!migration_manager->validateMigrationSource(config)) {
            std::cerr << "Invalid migration source: " << config.source_path << std::endl;
            return 1;
        }
        
        std::cout << "Starting migration from: " << config.source_path << std::endl;
        
        // Execute migration
        auto results = migration_manager->executeMigration(config);
        
        // Display results
        std::cout << "\nMigration Results:\n";
        std::cout << "==================\n";
        
        bool overall_success = true;
        for (const auto& result : results) {
            std::cout << "Data Type: " << static_cast<int>(result.data_type) << "\n";
            std::cout << "Success: " << (result.success ? "Yes" : "No") << "\n";
            std::cout << "Items Migrated: " << result.items_migrated << "\n";
            std::cout << "Items Failed: " << result.items_failed << "\n";
            std::cout << "Duration: " << result.duration_seconds << " seconds\n";
            
            if (!result.errors.empty()) {
                std::cout << "Errors:\n";
                for (const auto& error : result.errors) {
                    std::cout << "  - " << error << "\n";
                }
            }
            
            std::cout << "\n";
            
            if (!result.success) {
                overall_success = false;
            }
        }
        
        return overall_success ? 0 : 1;
        
    } catch (const std::exception& e) {
        std::cerr << "Migration failed: " << e.what() << std::endl;
        return 1;
    }
}

int main(int argc, char* argv[]) {
    std::cout << "OAOS Android Migration Tools v1.0.0" << std::endl;

    try {
        // Set up signal handlers
        signal(SIGINT, signalHandler);
        signal(SIGTERM, signalHandler);

        // Create and initialize the migration application
        g_app = std::make_unique<MigrationApp>();
        
        if (!g_app->initialize()) {
            std::cerr << "Failed to initialize migration tools" << std::endl;
            return 1;
        }

        // Parse command line arguments
        bool show_wizard = false;
        std::string source_path;
        std::string source_type = "backup";
        std::string data_types = "all";
        bool encrypt = false;
        bool verify = false;

        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            
            if (arg == "--help") {
                printUsage(argv[0]);
                return 0;
            } else if (arg == "--wizard") {
                show_wizard = true;
            } else if (arg == "--source" && i + 1 < argc) {
                source_path = argv[++i];
            } else if (arg == "--type" && i + 1 < argc) {
                source_type = argv[++i];
            } else if (arg == "--data" && i + 1 < argc) {
                data_types = argv[++i];
            } else if (arg == "--encrypt") {
                encrypt = true;
            } else if (arg == "--verify") {
                verify = true;
            } else {
                std::cerr << "Unknown option: " << arg << std::endl;
                printUsage(argv[0]);
                return 1;
            }
        }

        // Run migration wizard or command line migration
        if (show_wizard) {
            return runMigrationWizard();
        } else if (!source_path.empty()) {
            MigrationConfig config;
            config.source = parseSourceType(source_type);
            config.source_path = source_path;
            config.data_types = parseDataTypes(data_types);
            config.encrypt_during_transfer = encrypt;
            config.verify_integrity = verify;
            config.preserve_timestamps = true;
            config.skip_duplicates = true;
            config.progress_callback = showProgress;
            
            return runCommandLineMigration(config);
        } else {
            std::cout << "No migration source specified. Use --wizard or --source option." << std::endl;
            printUsage(argv[0]);
            return 1;
        }

    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Unknown fatal error occurred" << std::endl;
        return 1;
    }
}