#include "application.h"
#include <oaos/native_api.h>
#include <iostream>

int main(int argc, char* argv[]) {
    // Initialize OAOS Native API
    if (!oaos::native_api::initialize()) {
        std::cerr << "Failed to initialize OAOS Native API" << std::endl;
        return 1;
    }
    
    try {
        // Create and run application
        {{PROJECT_NAME}}::Application app;
        
        if (!app.initialize(argc, argv)) {
            std::cerr << "Failed to initialize application" << std::endl;
            return 1;
        }
        
        int result = app.run();
        
        app.shutdown();
        oaos::native_api::shutdown();
        
        return result;
        
    } catch (const std::exception& e) {
        std::cerr << "Application error: " << e.what() << std::endl;
        oaos::native_api::shutdown();
        return 1;
    }
}