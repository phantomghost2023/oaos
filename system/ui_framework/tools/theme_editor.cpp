#include "oaos/ui_framework.h"
#include <iostream>
#include <string>
#include <sstream>

void print_theme_colors(ui_theme_t* theme) {
    std::cout << "\nCurrent Theme Colors:" << std::endl;
    
    const char* color_names[] = {
        "primary", "on_primary", "secondary", "on_secondary",
        "surface", "on_surface", "background", "on_background",
        "error", "on_error", "outline", "surface_variant", "on_surface_variant"
    };
    
    for (const char* name : color_names) {
        ui_color_t color = ui_theme_get_color(theme, name);
        std::cout << "  " << name << ": rgba(" 
                  << static_cast<int>(color.r * 255) << ", "
                  << static_cast<int>(color.g * 255) << ", "
                  << static_cast<int>(color.b * 255) << ", "
                  << color.a << ")" << std::endl;
    }
}

ui_color_t parse_color(const std::string& color_str) {
    ui_color_t color = {1.0f, 1.0f, 1.0f, 1.0f};
    
    // Simple hex color parsing (#RRGGBB or #RRGGBBAA)
    if (color_str.length() >= 7 && color_str[0] == '#') {
        try {
            unsigned long hex_value = std::stoul(color_str.substr(1), nullptr, 16);
            
            if (color_str.length() == 7) {
                // #RRGGBB
                color.r = ((hex_value >> 16) & 0xFF) / 255.0f;
                color.g = ((hex_value >> 8) & 0xFF) / 255.0f;
                color.b = (hex_value & 0xFF) / 255.0f;
                color.a = 1.0f;
            } else if (color_str.length() == 9) {
                // #RRGGBBAA
                color.r = ((hex_value >> 24) & 0xFF) / 255.0f;
                color.g = ((hex_value >> 16) & 0xFF) / 255.0f;
                color.b = ((hex_value >> 8) & 0xFF) / 255.0f;
                color.a = (hex_value & 0xFF) / 255.0f;
            }
        } catch (const std::exception& e) {
            std::cerr << "Invalid color format: " << color_str << std::endl;
        }
    }
    
    return color;
}

void print_help() {
    std::cout << "\nTheme Editor Commands:" << std::endl;
    std::cout << "  show                    - Show current theme colors" << std::endl;
    std::cout << "  set <color_name> <hex>  - Set color (e.g., set primary #4A90E2)" << std::endl;
    std::cout << "  light                   - Switch to light theme" << std::endl;
    std::cout << "  dark                    - Switch to dark theme" << std::endl;
    std::cout << "  auto                    - Switch to auto theme" << std::endl;
    std::cout << "  help                    - Show this help" << std::endl;
    std::cout << "  quit                    - Exit theme editor" << std::endl;
}

int main() {
    std::cout << "OAOS UI Framework Theme Editor" << std::endl;
    
    // Initialize UI framework
    if (ui_framework_init(UI_GRAPHICS_OPENGL_ES) != 0) {
        std::cerr << "Failed to initialize UI framework" << std::endl;
        return 1;
    }
    
    // Create context and theme
    ui_context_t* context = ui_context_create(800, 600);
    if (!context) {
        std::cerr << "Failed to create UI context" << std::endl;
        ui_framework_cleanup();
        return 1;
    }
    
    ui_theme_t* theme = ui_theme_create(UI_THEME_LIGHT);
    if (!theme) {
        std::cerr << "Failed to create theme" << std::endl;
        ui_context_destroy(context);
        ui_framework_cleanup();
        return 1;
    }
    
    ui_theme_apply(context, theme);
    
    print_help();
    print_theme_colors(theme);
    
    std::string input;
    while (true) {
        std::cout << "\ntheme> ";
        std::getline(std::cin, input);
        
        if (input.empty()) {
            continue;
        }
        
        std::istringstream iss(input);
        std::string command;
        iss >> command;
        
        if (command == "quit" || command == "exit") {
            break;
        } else if (command == "help") {
            print_help();
        } else if (command == "show") {
            print_theme_colors(theme);
        } else if (command == "light") {
            ui_theme_destroy(theme);
            theme = ui_theme_create(UI_THEME_LIGHT);
            ui_theme_apply(context, theme);
            std::cout << "Switched to light theme" << std::endl;
            print_theme_colors(theme);
        } else if (command == "dark") {
            ui_theme_destroy(theme);
            theme = ui_theme_create(UI_THEME_DARK);
            ui_theme_apply(context, theme);
            std::cout << "Switched to dark theme" << std::endl;
            print_theme_colors(theme);
        } else if (command == "auto") {
            ui_theme_destroy(theme);
            theme = ui_theme_create(UI_THEME_AUTO);
            ui_theme_apply(context, theme);
            std::cout << "Switched to auto theme" << std::endl;
            print_theme_colors(theme);
        } else if (command == "set") {
            std::string color_name, color_value;
            iss >> color_name >> color_value;
            
            if (color_name.empty() || color_value.empty()) {
                std::cerr << "Usage: set <color_name> <hex_color>" << std::endl;
                continue;
            }
            
            ui_color_t color = parse_color(color_value);
            ui_theme_set_color(theme, color_name.c_str(), color);
            std::cout << "Set " << color_name << " to " << color_value << std::endl;
        } else {
            std::cerr << "Unknown command: " << command << std::endl;
            std::cout << "Type 'help' for available commands" << std::endl;
        }
    }
    
    // Cleanup
    ui_theme_destroy(theme);
    ui_context_destroy(context);
    ui_framework_cleanup();
    
    std::cout << "Theme editor closed" << std::endl;
    return 0;
}