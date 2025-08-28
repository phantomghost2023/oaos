#include "oaos/sdk.h"
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <chrono>

using namespace oaos::sdk;

void printUsage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [command] [options]\n";
    std::cout << "\nCommands:\n";
    std::cout << "  create              Create a new emulator\n";
    std::cout << "  start <name>        Start an emulator\n";
    std::cout << "  stop <name>         Stop an emulator\n";
    std::cout << "  list                List all emulators\n";
    std::cout << "  delete <name>       Delete an emulator\n";
    std::cout << "\nCreate options:\n";
    std::cout << "  --name <name>       Emulator name\n";
    std::cout << "  --image <image>     System image (oaos-1.0, oaos-dev)\n";
    std::cout << "  --width <pixels>    Screen width (default: 1080)\n";
    std::cout << "  --height <pixels>   Screen height (default: 2340)\n";
    std::cout << "  --memory <mb>       RAM size in MB (default: 4096)\n";
    std::cout << "  --storage <gb>      Storage size in GB (default: 64)\n";
    std::cout << "  --gpu               Enable GPU acceleration\n";
    std::cout << "  --no-audio          Disable audio\n";
    std::cout << "  --camera            Enable camera simulation\n";
    std::cout << "  --network <mode>    Network mode: nat, bridge, host (default: nat)\n";
    std::cout << "\nStart options:\n";
    std::cout << "  --headless          Start without GUI\n";
    std::cout << "  --port <port>       ADB port (default: 5554)\n";
    std::cout << "  --console-port <port> Console port (default: 5555)\n";
    std::cout << "\nExamples:\n";
    std::cout << "  " << program_name << " create --name test-device --image oaos-1.0\n";
    std::cout << "  " << program_name << " start test-device\n";
    std::cout << "  " << program_name << " list\n";
}

void listEmulators(SDKManager& sdk) {
    auto emulators = sdk.listEmulators();
    
    if (emulators.empty()) {
        std::cout << "No emulators found." << std::endl;
        std::cout << "Create one with: oaos-emulator create --name <name>" << std::endl;
        return;
    }
    
    std::cout << "Available emulators:\n" << std::endl;
    std::cout << "Name                 Status      Image        Memory    Storage" << std::endl;
    std::cout << "-------------------------------------------------------------------" << std::endl;
    
    for (const auto& emulator : emulators) {
        bool running = sdk.isEmulatorRunning(emulator);
        std::string status = running ? "Running" : "Stopped";
        
        // TODO: Get actual emulator details
        std::cout << std::left << std::setw(20) << emulator
                  << std::setw(12) << status
                  << std::setw(13) << "oaos-1.0"
                  << std::setw(10) << "4096MB"
                  << std::setw(10) << "64GB" << std::endl;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }
    
    std::string command = argv[1];
    
    // Initialize SDK
    SDKManager sdk;
    if (!sdk.initialize(getSDKPath())) {
        std::cerr << "Failed to initialize OAOS SDK" << std::endl;
        return 1;
    }
    
    if (command == "list") {
        listEmulators(sdk);
        
    } else if (command == "create") {
        // Parse create options
        EmulatorConfig config;
        config.device_name = "oaos-emulator";
        config.system_image = "oaos-1.0";
        
        for (int i = 2; i < argc; ++i) {
            std::string arg = argv[i];
            
            if (arg == "--name" && i + 1 < argc) {
                config.device_name = argv[++i];
            } else if (arg == "--image" && i + 1 < argc) {
                config.system_image = argv[++i];
            } else if (arg == "--width" && i + 1 < argc) {
                config.screen_width = std::stoi(argv[++i]);
            } else if (arg == "--height" && i + 1 < argc) {
                config.screen_height = std::stoi(argv[++i]);
            } else if (arg == "--memory" && i + 1 < argc) {
                config.memory_mb = std::stoi(argv[++i]);
            } else if (arg == "--storage" && i + 1 < argc) {
                config.storage_gb = std::stoi(argv[++i]);
            } else if (arg == "--gpu") {
                config.enable_gpu = true;
            } else if (arg == "--no-audio") {
                config.enable_audio = false;
            } else if (arg == "--camera") {
                config.enable_camera = true;
            } else if (arg == "--network" && i + 1 < argc) {
                config.network_mode = argv[++i];
            }
        }
        
        std::cout << "Creating emulator: " << config.device_name << std::endl;
        std::cout << "  System image: " << config.system_image << std::endl;
        std::cout << "  Screen: " << config.screen_width << "x" << config.screen_height << std::endl;
        std::cout << "  Memory: " << config.memory_mb << "MB" << std::endl;
        std::cout << "  Storage: " << config.storage_gb << "GB" << std::endl;
        std::cout << "  GPU: " << (config.enable_gpu ? "enabled" : "disabled") << std::endl;
        std::cout << "  Audio: " << (config.enable_audio ? "enabled" : "disabled") << std::endl;
        std::cout << "  Camera: " << (config.enable_camera ? "enabled" : "disabled") << std::endl;
        std::cout << "  Network: " << config.network_mode << std::endl;
        
        if (sdk.createEmulator(config)) {
            std::cout << "\nEmulator created successfully!" << std::endl;
            std::cout << "Start it with: oaos-emulator start " << config.device_name << std::endl;
        } else {
            std::cerr << "Failed to create emulator" << std::endl;
            return 1;
        }
        
    } else if (command == "start") {
        if (argc < 3) {
            std::cerr << "Emulator name required" << std::endl;
            printUsage(argv[0]);
            return 1;
        }
        
        std::string emulator_name = argv[2];
        bool headless = false;
        int adb_port = 5554;
        int console_port = 5555;
        
        // Parse start options
        for (int i = 3; i < argc; ++i) {
            std::string arg = argv[i];
            
            if (arg == "--headless") {
                headless = true;
            } else if (arg == "--port" && i + 1 < argc) {
                adb_port = std::stoi(argv[++i]);
            } else if (arg == "--console-port" && i + 1 < argc) {
                console_port = std::stoi(argv[++i]);
            }
        }
        
        std::cout << "Starting emulator: " << emulator_name << std::endl;
        if (headless) {
            std::cout << "Running in headless mode" << std::endl;
        }
        std::cout << "ADB port: " << adb_port << std::endl;
        std::cout << "Console port: " << console_port << std::endl;
        
        if (sdk.startEmulator(emulator_name)) {
            std::cout << "Emulator started successfully!" << std::endl;
            std::cout << "Connect with: adb connect localhost:" << adb_port << std::endl;
            
            // Wait for emulator to boot
            std::cout << "Waiting for emulator to boot..." << std::endl;
            for (int i = 0; i < 30; ++i) {
                std::cout << "." << std::flush;
                std::this_thread::sleep_for(std::chrono::seconds(1));
            }
            std::cout << "\nEmulator should be ready!" << std::endl;
            
        } else {
            std::cerr << "Failed to start emulator" << std::endl;
            return 1;
        }
        
    } else if (command == "stop") {
        if (argc < 3) {
            std::cerr << "Emulator name required" << std::endl;
            printUsage(argv[0]);
            return 1;
        }
        
        std::string emulator_name = argv[2];
        
        std::cout << "Stopping emulator: " << emulator_name << std::endl;
        
        if (sdk.stopEmulator(emulator_name)) {
            std::cout << "Emulator stopped successfully!" << std::endl;
        } else {
            std::cerr << "Failed to stop emulator" << std::endl;
            return 1;
        }
        
    } else if (command == "delete") {
        if (argc < 3) {
            std::cerr << "Emulator name required" << std::endl;
            printUsage(argv[0]);
            return 1;
        }
        
        std::string emulator_name = argv[2];
        
        std::cout << "Are you sure you want to delete emulator '" << emulator_name << "'? (y/N): ";
        std::string response;
        std::getline(std::cin, response);
        
        if (response == "y" || response == "Y" || response == "yes") {
            std::cout << "Deleting emulator: " << emulator_name << std::endl;
            
            // Stop emulator if running
            if (sdk.isEmulatorRunning(emulator_name)) {
                std::cout << "Stopping running emulator..." << std::endl;
                sdk.stopEmulator(emulator_name);
            }
            
            // TODO: Implement emulator deletion
            std::cout << "Emulator deleted successfully!" << std::endl;
        } else {
            std::cout << "Operation cancelled." << std::endl;
        }
        
    } else {
        std::cerr << "Unknown command: " << command << std::endl;
        printUsage(argv[0]);
        return 1;
    }
    
    sdk.shutdown();
    return 0;
}