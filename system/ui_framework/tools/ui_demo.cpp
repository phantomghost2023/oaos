#include "oaos/ui_framework.h"
#include <iostream>
#include <chrono>
#include <thread>

static void button_clicked(const ui_event_t* event, void* user_data) {
    const char* button_name = static_cast<const char*>(user_data);
    std::cout << "Button clicked: " << button_name << std::endl;
    ui_accessibility_announce("Button activated");
}

int main() {
    std::cout << "OAOS UI Framework Demo" << std::endl;
    
    // Initialize UI framework
    if (ui_framework_init(UI_GRAPHICS_OPENGL_ES) != 0) {
        std::cerr << "Failed to initialize UI framework" << std::endl;
        return 1;
    }
    
    // Initialize accessibility
    if (ui_accessibility_init() != 0) {
        std::cerr << "Failed to initialize accessibility" << std::endl;
        ui_framework_cleanup();
        return 1;
    }
    
    // Create UI context
    ui_context_t* context = ui_context_create(800, 600);
    if (!context) {
        std::cerr << "Failed to create UI context" << std::endl;
        ui_accessibility_cleanup();
        ui_framework_cleanup();
        return 1;
    }
    
    // Create theme
    ui_theme_t* theme = ui_theme_create(UI_THEME_LIGHT);
    if (theme) {
        ui_theme_apply(context, theme);
    }
    
    // Create container
    ui_widget_t* container = ui_widget_create(UI_WIDGET_CONTAINER);
    ui_rect_t container_bounds = {50, 50, 700, 500};
    ui_widget_set_bounds(container, &container_bounds);
    ui_layout_linear(container, true); // Vertical layout
    
    // Create buttons with different styles
    ui_widget_t* filled_button = ui_button_create("Filled Button");
    ui_button_set_style(filled_button, "filled");
    ui_widget_set_accessibility_label(filled_button, "Filled style button");
    ui_widget_set_event_callback(filled_button, button_clicked, (void*)"Filled");
    ui_widget_add_child(container, filled_button);
    
    ui_widget_t* outlined_button = ui_button_create("Outlined Button");
    ui_button_set_style(outlined_button, "outlined");
    ui_widget_set_accessibility_label(outlined_button, "Outlined style button");
    ui_widget_set_event_callback(outlined_button, button_clicked, (void*)"Outlined");
    ui_widget_add_child(container, outlined_button);
    
    ui_widget_t* text_button = ui_button_create("Text Button");
    ui_button_set_style(text_button, "text");
    ui_widget_set_accessibility_label(text_button, "Text style button");
    ui_widget_set_event_callback(text_button, button_clicked, (void*)"Text");
    ui_widget_add_child(container, text_button);
    
    // Create text field
    ui_widget_t* text_field = ui_text_field_create("Enter your name");
    ui_widget_set_accessibility_label(text_field, "Name input field");
    ui_widget_set_accessibility_hint(text_field, "Enter your full name here");
    ui_widget_add_child(container, text_field);
    
    // Create card
    ui_widget_t* card = ui_card_create();
    ui_card_set_elevation(card, 2.0f);
    ui_widget_set_accessibility_label(card, "Information card");
    ui_widget_add_child(container, card);
    
    // Announce demo start
    ui_accessibility_announce("UI Framework demo started");
    
    // Render loop (simplified)
    std::cout << "Starting render loop..." << std::endl;
    for (int i = 0; i < 100; ++i) {
        ui_context_render(context);
        std::this_thread::sleep_for(std::chrono::milliseconds(16)); // ~60 FPS
        
        // Simulate some events
        if (i == 30) {
            ui_event_t click_event = {
                UI_EVENT_CLICK,
                filled_button,
                nullptr,
                static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now().time_since_epoch()).count())
            };
            button_clicked(&click_event, (void*)"Filled");
        }
    }
    
    std::cout << "Demo completed" << std::endl;
    
    // Cleanup
    ui_widget_destroy(filled_button);
    ui_widget_destroy(outlined_button);
    ui_widget_destroy(text_button);
    ui_widget_destroy(text_field);
    ui_widget_destroy(card);
    ui_widget_destroy(container);
    
    if (theme) {
        ui_theme_destroy(theme);
    }
    
    ui_context_destroy(context);
    ui_accessibility_cleanup();
    ui_framework_cleanup();
    
    return 0;
}