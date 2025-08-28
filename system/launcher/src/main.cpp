#include "oaos/launcher.h"
#include <iostream>
#include <signal.h>
#include <unistd.h>

static launcher_context_t* g_launcher_context = nullptr;

void signal_handler(int signal) {
    std::cout << "Received signal " << signal << ", shutting down launcher..." << std::endl;
    
    if (g_launcher_context) {
        launcher_stop(g_launcher_context);
    }
}

void launcher_event_handler(launcher_event_type_t event, void* data, void* user_data) {
    (void)user_data;
    
    switch (event) {
        case LAUNCHER_EVENT_APP_LAUNCHED:
            std::cout << "App launched: " << (char*)data << std::endl;
            break;
        case LAUNCHER_EVENT_APP_INSTALLED:
            std::cout << "App installed: " << (char*)data << std::endl;
            break;
        case LAUNCHER_EVENT_APP_UNINSTALLED:
            std::cout << "App uninstalled: " << (char*)data << std::endl;
            break;
        case LAUNCHER_EVENT_WIDGET_ADDED:
            std::cout << "Widget added: " << (char*)data << std::endl;
            break;
        case LAUNCHER_EVENT_WIDGET_REMOVED:
            std::cout << "Widget removed: " << (char*)data << std::endl;
            break;
        case LAUNCHER_EVENT_WALLPAPER_CHANGED:
            std::cout << "Wallpaper changed: " << (char*)data << std::endl;
            break;
        case LAUNCHER_EVENT_THEME_CHANGED:
            std::cout << "Theme changed: " << (char*)data << std::endl;
            break;
    }
}

void gesture_handler(launcher_gesture_t gesture, float x, float y, void* user_data) {
    (void)user_data;
    
    const char* gesture_names[] = {
        "Swipe Up", "Swipe Down", "Swipe Left", "Swipe Right",
        "Pinch In", "Pinch Out", "Double Tap", "Long Press"
    };
    
    if (gesture < sizeof(gesture_names) / sizeof(gesture_names[0])) {
        std::cout << "Gesture detected: " << gesture_names[gesture] 
                  << " at (" << x << ", " << y << ")" << std::endl;
    }
}

int main(int argc, char* argv[]) {
    std::cout << "OAOS System Launcher starting..." << std::endl;
    
    // Set up signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    // Parse command line arguments
    bool enable_debug = false;
    bool enable_accessibility = false;
    
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--debug") == 0) {
            enable_debug = true;
        } else if (strcmp(argv[i], "--accessibility") == 0) {
            enable_accessibility = true;
        } else if (strcmp(argv[i], "--help") == 0) {
            std::cout << "Usage: " << argv[0] << " [options]\n";
            std::cout << "Options:\n";
            std::cout << "  --debug         Enable debug mode\n";
            std::cout << "  --accessibility Enable accessibility features\n";
            std::cout << "  --help          Show this help message\n";
            return 0;
        }
    }
    
    // Configure launcher
    launcher_config_t config = {};
    config.grid_columns = 4;
    config.grid_rows = 6;
    config.enable_widgets = true;
    config.enable_gestures = true;
    config.enable_search = true;
    config.enable_categories = true;
    strcpy(config.wallpaper_path, "/usr/share/oaos-launcher/wallpapers/default.png");
    strcpy(config.theme_name, "material");
    config.dark_mode = false;
    config.icon_size = 64;
    config.animation_duration = 300;
    
    // Initialize launcher
    if (launcher_init(&config, &g_launcher_context) != 0) {
        std::cerr << "Failed to initialize launcher" << std::endl;
        return 1;
    }
    
    // Register event handlers
    launcher_register_event_callback(g_launcher_context, launcher_event_handler, nullptr);
    launcher_register_gesture_handler(g_launcher_context, gesture_handler, nullptr);
    
    // Enable accessibility if requested
    if (enable_accessibility) {
        launcher_enable_accessibility(g_launcher_context, true);
        std::cout << "Accessibility features enabled" << std::endl;
    }
    
    if (enable_debug) {
        std::cout << "Debug mode enabled" << std::endl;
        
        // Add some test app shortcuts
        launcher_add_widget(g_launcher_context, "clock", 0, 0);
        launcher_add_widget(g_launcher_context, "weather", 2, 0);
        
        // Test app search
        app_info_t search_results[10];
        size_t result_count = 10;
        if (launcher_search_apps(g_launcher_context, "settings", search_results, &result_count) == 0) {
            std::cout << "Found " << result_count << " apps matching 'settings'" << std::endl;
        }
    }
    
    std::cout << "Launcher initialized successfully" << std::endl;
    
    // Run launcher main loop
    int result = launcher_run(g_launcher_context);
    
    if (result != 0) {
        std::cerr << "Launcher run failed with error: " << result << std::endl;
    }
    
    // Cleanup
    std::cout << "Cleaning up launcher..." << std::endl;
    launcher_cleanup(g_launcher_context);
    g_launcher_context = nullptr;
    
    std::cout << "OAOS System Launcher stopped" << std::endl;
    return result;
}