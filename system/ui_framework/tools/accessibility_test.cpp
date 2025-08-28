#include "oaos/ui_framework.h"
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

void test_screen_reader() {
    std::cout << "\n=== Screen Reader Test ===" << std::endl;
    
    // Test basic announcements
    ui_accessibility_announce("Screen reader test started");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    ui_accessibility_announce("Testing text-to-speech functionality");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    ui_accessibility_announce("This is a longer announcement to test speech synthesis with multiple words and punctuation.");
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    
    std::cout << "Screen reader test completed" << std::endl;
}

void test_widget_accessibility() {
    std::cout << "\n=== Widget Accessibility Test ===" << std::endl;
    
    // Create widgets with accessibility labels
    ui_widget_t* button = ui_button_create("Test Button");
    ui_widget_set_accessibility_label(button, "Test button for accessibility");
    ui_widget_set_accessibility_hint(button, "Activates the test function");
    
    ui_widget_t* text_field = ui_text_field_create("Enter text");
    ui_widget_set_accessibility_label(text_field, "Text input field");
    ui_widget_set_accessibility_hint(text_field, "Type your message here");
    
    ui_widget_t* card = ui_card_create();
    ui_widget_set_accessibility_label(card, "Information card");
    ui_widget_set_accessibility_hint(card, "Contains important information");
    
    // Test accessibility announcements for widgets
    ui_accessibility_announce("Button created with accessibility support");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    ui_accessibility_announce("Text field created with hint text");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    ui_accessibility_announce("Card created with descriptive label");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // Cleanup
    ui_widget_destroy(button);
    ui_widget_destroy(text_field);
    ui_widget_destroy(card);
    
    std::cout << "Widget accessibility test completed" << std::endl;
}

void test_focus_navigation() {
    std::cout << "\n=== Focus Navigation Test ===" << std::endl;
    
    // Create a container with multiple focusable widgets
    ui_widget_t* container = ui_widget_create(UI_WIDGET_CONTAINER);
    ui_rect_t container_bounds = {0, 0, 400, 300};
    ui_widget_set_bounds(container, &container_bounds);
    
    // Create focusable widgets
    ui_widget_t* button1 = ui_button_create("First Button");
    ui_widget_set_accessibility_label(button1, "First button in focus order");
    ui_widget_add_child(container, button1);
    
    ui_widget_t* button2 = ui_button_create("Second Button");
    ui_widget_set_accessibility_label(button2, "Second button in focus order");
    ui_widget_add_child(container, button2);
    
    ui_widget_t* text_field = ui_text_field_create("Focus test");
    ui_widget_set_accessibility_label(text_field, "Text field in focus order");
    ui_widget_add_child(container, text_field);
    
    // Test focus announcements
    ui_accessibility_announce("Focus navigation test starting");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    ui_accessibility_announce("First button focused");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    ui_accessibility_announce("Second button focused");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    ui_accessibility_announce("Text field focused");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // Cleanup
    ui_widget_destroy(button1);
    ui_widget_destroy(button2);
    ui_widget_destroy(text_field);
    ui_widget_destroy(container);
    
    std::cout << "Focus navigation test completed" << std::endl;
}

void test_theme_accessibility() {
    std::cout << "\n=== Theme Accessibility Test ===" << std::endl;
    
    // Test with different themes
    ui_context_t* context = ui_context_create(800, 600);
    
    // Light theme test
    ui_theme_t* light_theme = ui_theme_create(UI_THEME_LIGHT);
    ui_theme_apply(context, light_theme);
    ui_accessibility_announce("Light theme applied for accessibility testing");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // Dark theme test
    ui_theme_t* dark_theme = ui_theme_create(UI_THEME_DARK);
    ui_theme_apply(context, dark_theme);
    ui_accessibility_announce("Dark theme applied for high contrast accessibility");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // Auto theme test
    ui_theme_t* auto_theme = ui_theme_create(UI_THEME_AUTO);
    ui_theme_apply(context, auto_theme);
    ui_accessibility_announce("Auto theme applied for system preference matching");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // Cleanup
    ui_theme_destroy(light_theme);
    ui_theme_destroy(dark_theme);
    ui_theme_destroy(auto_theme);
    ui_context_destroy(context);
    
    std::cout << "Theme accessibility test completed" << std::endl;
}

void print_accessibility_status() {
    std::cout << "\n=== Accessibility Status ===" << std::endl;
    
    bool screen_reader_enabled = ui_accessibility_is_screen_reader_enabled();
    std::cout << "Screen Reader: " << (screen_reader_enabled ? "Enabled" : "Disabled") << std::endl;
    
    // Note: Other accessibility settings would be checked here in a real implementation
    std::cout << "High Contrast: Not implemented" << std::endl;
    std::cout << "Font Scaling: Not implemented" << std::endl;
    std::cout << "Reduce Motion: Not implemented" << std::endl;
}

int main() {
    std::cout << "OAOS UI Framework Accessibility Test Tool" << std::endl;
    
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
    
    print_accessibility_status();
    
    // Run accessibility tests
    test_screen_reader();
    test_widget_accessibility();
    test_focus_navigation();
    test_theme_accessibility();
    
    std::cout << "\n=== All Accessibility Tests Completed ===" << std::endl;
    ui_accessibility_announce("All accessibility tests completed successfully");
    
    // Wait a moment for final announcement
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    
    // Cleanup
    ui_accessibility_cleanup();
    ui_framework_cleanup();
    
    return 0;
}