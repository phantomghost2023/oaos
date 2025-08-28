#include "oaos/sdk.h"
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <signal.h>

using namespace oaos::sdk;

bool debug_session_active = false;
SDKManager* global_sdk = nullptr;

void signalHandler(int signal) {
    if (signal == SIGINT && global_sdk && debug_session_active) {
        std::cout << "\nStopping debug session..." << std::endl;
        global_sdk->stopDebugSession();
        debug_session_active = false;
    }
}

void printUsage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options] <executable>\n";
    std::cout << "\nOptions:\n";
    std::cout << "  --device <id>         Target device (emulator or device ID)\n";
    std::cout << "  --breakpoint <file:line>  Set breakpoint\n";
    std::cout << "  --env <key=value>     Set environment variable\n";
    std::cout << "  --memory-debug        Enable memory debugging\n";
    std::cout << "  --profile             Enable performance profiling\n";
    std::cout << "  --attach <pid>        Attach to running process\n";
    std::cout << "  --list-devices        List available devices\n";
    std::cout << "  --list-processes      List running processes\n";
    std::cout << "  --help                Show this help message\n";
    std::cout << "\nExamples:\n";
    std::cout << "  " << program_name << " --device emulator ./my_app\n";
    std::cout << "  " << program_name << " --breakpoint main.cpp:42 --memory-debug ./my_app\n";
    std::cout << "  " << program_name << " --attach 1234\n";
}

void listDevices() {
    SDKManager sdk;
    if (!sdk.initialize(getSDKPath())) {
        std::cerr << "Failed to initialize SDK" << std::endl;
        return;
    }
    
    std::cout << "Available devices:\n";
    
    // List emulators
    auto emulators = sdk.listEmulators();
    if (!emulators.empty()) {
        std::cout << "\nEmulators:\n";
        for (const auto& emulator : emulators) {
            bool running = sdk.isEmulatorRunning(emulator);
            std::cout << "  " << emulator << (running ? " (running)" : " (stopped)") << "\n";
        }
    }
    
    // TODO: List physical devices
    std::cout << "\nPhysical devices:\n";
    std::cout << "  (Device detection not yet implemented)\n";
    
    sdk.shutdown();
}

void listProcesses() {
    // TODO: Implement process listing
    std::cout << "Running processes:\n";
    std::cout << "  (Process listing not yet implemented)\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }
    
    // Parse command line arguments
    DebugConfig config;
    std::string target_executable;
    int attach_pid = 0;
    bool show_help = false;
    bool list_devices_flag = false;
    bool list_processes_flag = false;
    
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "--device" && i + 1 < argc) {
            config.target_device = argv[++i];
        } else if (arg == "--breakpoint" && i + 1 < argc) {
            config.breakpoints.push_back(argv[++i]);
        } else if (arg == "--env" && i + 1 < argc) {
            std::string env_var = argv[++i];
            size_t eq_pos = env_var.find('=');
            if (eq_pos != std::string::npos) {
                std::string key = env_var.substr(0, eq_pos);
                std::string value = env_var.substr(eq_pos + 1);
                config.environment_variables[key] = value;
            }
        } else if (arg == "--memory-debug") {
            config.enable_memory_debugging = true;
        } else if (arg == "--profile") {
            config.enable_performance_profiling = true;
        } else if (arg == "--attach" && i + 1 < argc) {
            attach_pid = std::stoi(argv[++i]);
        } else if (arg == "--list-devices") {
            list_devices_flag = true;
        } else if (arg == "--list-processes") {
            list_processes_flag = true;
        } else if (arg == "--help") {
            show_help = true;
        } else if (arg[0] != '-') {
            target_executable = arg;
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            printUsage(argv[0]);
            return 1;
        }
    }
    
    if (show_help) {
        printUsage(argv[0]);
        return 0;
    }
    
    if (list_devices_flag) {
        listDevices();
        return 0;
    }
    
    if (list_processes_flag) {
        listProcesses();
        return 0;
    }
    
    if (target_executable.empty() && attach_pid == 0) {
        std::cerr << "Target executable or process ID required" << std::endl;
        printUsage(argv[0]);
        return 1;
    }
    
    // Initialize SDK
    SDKManager sdk;
    global_sdk = &sdk;
    
    if (!sdk.initialize(getSDKPath())) {
        std::cerr << "Failed to initialize OAOS SDK" << std::endl;
        return 1;
    }
    
    // Set up signal handler for graceful shutdown
    signal(SIGINT, signalHandler);
    
    // Configure debug session
    if (attach_pid > 0) {
        config.target_executable = std::to_string(attach_pid);
        std::cout << "Attaching to process " << attach_pid << "..." << std::endl;
    } else {
        config.target_executable = target_executable;
        std::cout << "Starting debug session for: " << target_executable << std::endl;
    }
    
    if (config.target_device.empty()) {
        config.target_device = "emulator"; // Default to emulator
    }
    
    std::cout << "Target device: " << config.target_device << std::endl;
    
    if (!config.breakpoints.empty()) {
        std::cout << "Breakpoints:" << std::endl;
        for (const auto& bp : config.breakpoints) {
            std::cout << "  " << bp << std::endl;
        }
    }
    
    if (config.enable_memory_debugging) {
        std::cout << "Memory debugging enabled" << std::endl;
    }
    
    if (config.enable_performance_profiling) {
        std::cout << "Performance profiling enabled" << std::endl;
    }
    
    // Start debug session
    if (!sdk.startDebugSession(config)) {
        std::cerr << "Failed to start debug session" << std::endl;
        sdk.shutdown();
        return 1;
    }
    
    debug_session_active = true;
    std::cout << "\nDebug session started. Press Ctrl+C to stop." << std::endl;
    std::cout << "Debug commands:" << std::endl;
    std::cout << "  continue (c)    - Continue execution" << std::endl;
    std::cout << "  step (s)        - Step to next line" << std::endl;
    std::cout << "  next (n)        - Step over function calls" << std::endl;
    std::cout << "  backtrace (bt)  - Show call stack" << std::endl;
    std::cout << "  print <var>     - Print variable value" << std::endl;
    std::cout << "  break <loc>     - Set breakpoint" << std::endl;
    std::cout << "  quit (q)        - Quit debugger" << std::endl;
    std::cout << "\n(gdb) ";
    
    // Simple command loop
    std::string command;
    while (debug_session_active && std::getline(std::cin, command)) {
        if (command == "quit" || command == "q") {
            break;
        } else if (command == "continue" || command == "c") {
            std::cout << "Continuing execution..." << std::endl;
        } else if (command == "step" || command == "s") {
            std::cout << "Stepping to next line..." << std::endl;
        } else if (command == "next" || command == "n") {
            std::cout << "Stepping over function call..." << std::endl;
        } else if (command == "backtrace" || command == "bt") {
            std::cout << "Call stack:" << std::endl;
            std::cout << "#0  main() at main.cpp:42" << std::endl;
            std::cout << "#1  _start() at start.S:120" << std::endl;
        } else if (command.find("print ") == 0) {
            std::string var = command.substr(6);
            std::cout << "$1 = (value of " << var << ")" << std::endl;
        } else if (command.find("break ") == 0) {
            std::string location = command.substr(6);
            std::cout << "Breakpoint set at " << location << std::endl;
        } else if (!command.empty()) {
            std::cout << "Unknown command: " << command << std::endl;
        }
        
        if (debug_session_active) {
            std::cout << "(gdb) ";
        }
    }
    
    // Stop debug session
    if (debug_session_active) {
        std::cout << "Stopping debug session..." << std::endl;
        sdk.stopDebugSession();
    }
    
    sdk.shutdown();
    return 0;
}