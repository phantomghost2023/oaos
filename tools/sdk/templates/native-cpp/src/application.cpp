#include "application.h"
#include <oaos/ui_framework.h>
#include <iostream>

namespace {{PROJECT_NAME}} {

Application::Application() : running_(false) {}

Application::~Application() = default;

bool Application::initialize(int argc, char* argv[]) {
    try {
        // Initialize UI framework
        ui_context_ = std::make_unique<oaos::ui::UIContext>();
        if (!ui_context_->initialize()) {
            std::cerr << "Failed to initialize UI context" << std::endl;
            return false;
        }
        
        // Create main window
        oaos::ui::WindowConfig window_config;
        window_config.title = "{{PROJECT_NAME}}";
        window_config.width = 800;
        window_config.height = 600;
        window_config.resizable = true;
        
        main_window_ = ui_context_->createWindow(window_config);
        if (!main_window_) {
            std::cerr << "Failed to create main window" << std::endl;
            return false;
        }
        
        // Setup UI
        setupUI();
        
        running_ = true;
        return true;
        
    } catch (const std::exception& e) {
        std::cerr << "Initialization error: " << e.what() << std::endl;
        return false;
    }
}

int Application::run() {
    if (!running_) {
        return 1;
    }
    
    std::cout << "{{PROJECT_NAME}} is running..." << std::endl;
    
    // Main event loop
    while (running_) {
        handleEvents();
        
        // Update UI
        if (main_window_) {
            main_window_->update();
            main_window_->render();
        }
        
        // Check if window should close
        if (main_window_ && main_window_->shouldClose()) {
            running_ = false;
        }
    }
    
    return 0;
}

void Application::shutdown() {
    running_ = false;
    
    if (main_window_) {
        main_window_.reset();
    }
    
    if (ui_context_) {
        ui_context_->shutdown();
        ui_context_.reset();
    }
}

void Application::setupUI() {
    if (!main_window_) {
        return;
    }
    
    // Create a simple UI layout
    auto root_layout = main_window_->createVerticalLayout();
    
    // Add title label
    auto title_label = main_window_->createLabel("Welcome to {{PROJECT_NAME}}!");
    title_label->setFontSize(24);
    title_label->setAlignment(oaos::ui::Alignment::CENTER);
    root_layout->addWidget(title_label);
    
    // Add description
    auto desc_label = main_window_->createLabel("{{PROJECT_DESCRIPTION}}");
    desc_label->setAlignment(oaos::ui::Alignment::CENTER);
    root_layout->addWidget(desc_label);
    
    // Add button
    auto button = main_window_->createButton("Click Me!");
    button->setOnClickCallback([this]() {
        std::cout << "Button clicked!" << std::endl;
        // Add your button click logic here
    });
    root_layout->addWidget(button);
    
    // Set the root layout
    main_window_->setRootLayout(root_layout);
}

void Application::handleEvents() {
    if (ui_context_) {
        ui_context_->processEvents();
    }
}

} // namespace {{PROJECT_NAME}}