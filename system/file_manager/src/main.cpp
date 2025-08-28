#include "oaos/file_manager.h"
#include <iostream>
#include <memory>
#include <signal.h>

using namespace oaos::file_manager;

// Global app instance for signal handling
std::unique_ptr<FileManagerApp> g_app;

void signalHandler(int signal) {
    std::cout << "\nReceived signal " << signal << ", shutting down..." << std::endl;
    if (g_app) {
        g_app->shutdown();
    }
    exit(0);
}

int main(int argc, char* argv[]) {
    std::cout << "Starting OAOS File Manager Application..." << std::endl;

    try {
        // Set up signal handlers
        signal(SIGINT, signalHandler);
        signal(SIGTERM, signalHandler);

        // Create and initialize the file manager application
        g_app = std::make_unique<FileManagerApp>();
        
        if (!g_app->initialize()) {
            std::cerr << "Failed to initialize file manager application" << std::endl;
            return 1;
        }

        std::cout << "File manager application initialized successfully" << std::endl;
        std::cout << "Starting main application loop..." << std::endl;

        // Run the application
        g_app->run();

        std::cout << "File manager application finished" << std::endl;
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Unknown fatal error occurred" << std::endl;
        return 1;
    }
}