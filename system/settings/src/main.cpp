#include "oaos/settings.h"
#include <iostream>
#include <memory>
#include <signal.h>

using namespace oaos::settings;

// Global app instance for signal handling
std::unique_ptr<SettingsApp> g_app;

void signalHandler(int signal) {
    std::cout << "\nReceived signal " << signal << ", shutting down..." << std::endl;
    if (g_app) {
        g_app->shutdown();
    }
    exit(0);
}

int main(int argc, char* argv[]) {
    std::cout << "Starting OAOS Settings Application..." << std::endl;

    try {
        // Set up signal handlers
        signal(SIGINT, signalHandler);
        signal(SIGTERM, signalHandler);

        // Create and initialize the settings application
        g_app = std::make_unique<SettingsApp>();
        
        if (!g_app->initialize()) {
            std::cerr << "Failed to initialize settings application" << std::endl;
            return 1;
        }

        std::cout << "Settings application initialized successfully" << std::endl;
        std::cout << "Starting main application loop..." << std::endl;

        // Run the application
        g_app->run();

        std::cout << "Settings application finished" << std::endl;
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Unknown fatal error occurred" << std::endl;
        return 1;
    }
}