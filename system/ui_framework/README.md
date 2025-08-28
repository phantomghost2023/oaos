# OAOS UI Framework

The OAOS UI Framework is a modern, accessibility-first user interface framework designed for the Open Android OS. It provides a comprehensive set of tools for building native applications with Material Design 3 compatibility, full accessibility support, and flexible theming.

## Features

### Core Features
- **Modern Graphics Stack**: Support for both Vulkan and OpenGL ES rendering backends
- **Material Design 3**: Complete implementation of Material Design 3 components and theming
- **Accessibility First**: Built-in screen reader support, focus management, and WCAG compliance
- **Flexible Theming**: Light, dark, and auto themes with full customization support
- **Cross-Platform**: Designed to work across different hardware platforms and form factors

### Components
- **Buttons**: Filled, outlined, text, elevated, and tonal button styles
- **Cards**: Elevated cards with customizable elevation and content
- **Text Fields**: Material Design text input with hints and validation
- **Containers**: Flexible layout containers with linear, grid, and flex layouts
- **Lists**: Scrollable lists with selection and accessibility support

### Accessibility Features
- **Screen Reader**: Built-in text-to-speech engine with customizable voice settings
- **Focus Management**: Automatic focus ordering and keyboard navigation
- **Touch Exploration**: Support for touch-based screen reader navigation
- **High Contrast**: Theme support for users with visual impairments
- **Font Scaling**: Adjustable font sizes for better readability

## Architecture

The UI Framework is built with a layered architecture:

```
┌─────────────────────────────────────┐
│           Application Layer         │
├─────────────────────────────────────┤
│          Widget Components          │
├─────────────────────────────────────┤
│         Layout & Theming            │
├─────────────────────────────────────┤
│        Accessibility Layer          │
├─────────────────────────────────────┤
│         Graphics Backend            │
│      (Vulkan / OpenGL ES)           │
└─────────────────────────────────────┘
```

## Quick Start

### Basic Usage

```c
#include "oaos/ui_framework.h"

int main() {
    // Initialize the framework
    ui_framework_init(UI_GRAPHICS_OPENGL_ES);
    ui_accessibility_init();
    
    // Create a UI context
    ui_context_t* context = ui_context_create(800, 600);
    
    // Create and configure widgets
    ui_widget_t* button = ui_button_create("Hello World");
    ui_button_set_style(button, "filled");
    ui_widget_set_accessibility_label(button, "Hello world button");
    
    ui_rect_t bounds = {100, 100, 200, 50};
    ui_widget_set_bounds(button, &bounds);
    
    // Apply theme
    ui_theme_t* theme = ui_theme_create(UI_THEME_LIGHT);
    ui_theme_apply(context, theme);
    
    // Render loop
    for (int i = 0; i < 60; ++i) {
        ui_context_render(context);
        // Add your frame timing here
    }
    
    // Cleanup
    ui_widget_destroy(button);
    ui_theme_destroy(theme);
    ui_context_destroy(context);
    ui_accessibility_cleanup();
    ui_framework_cleanup();
    
    return 0;
}
```

### Creating Custom Layouts

```c
// Create a container with linear layout
ui_widget_t* container = ui_widget_create(UI_WIDGET_CONTAINER);
ui_layout_linear(container, true); // Vertical layout

// Add child widgets
ui_widget_t* title = ui_button_create("Title");
ui_widget_t* subtitle = ui_button_create("Subtitle");
ui_widget_add_child(container, title);
ui_widget_add_child(container, subtitle);

// Grid layout example
ui_widget_t* grid = ui_widget_create(UI_WIDGET_CONTAINER);
ui_layout_grid(grid, 2, 2); // 2x2 grid
```

### Theming

```c
// Create and customize a theme
ui_theme_t* custom_theme = ui_theme_create(UI_THEME_LIGHT);

// Set custom colors
ui_color_t brand_color = {0.2f, 0.4f, 0.8f, 1.0f};
ui_theme_set_color(custom_theme, "primary", brand_color);

// Apply to context
ui_theme_apply(context, custom_theme);
```

### Accessibility

```c
// Enable accessibility features
ui_accessibility_init();

// Set widget accessibility properties
ui_widget_set_accessibility_label(widget, "Submit form");
ui_widget_set_accessibility_hint(widget, "Submits the current form data");

// Make announcements
ui_accessibility_announce("Form submitted successfully");

// Check screen reader status
if (ui_accessibility_is_screen_reader_enabled()) {
    // Provide additional accessibility features
}
```

## Building

The UI Framework uses CMake for building:

```bash
mkdir build
cd build
cmake ..
make
```

### Dependencies

- CMake 3.16 or later
- C++17 compatible compiler
- Vulkan SDK (for Vulkan backend)
- OpenGL ES 2.0+ (for OpenGL backend)
- EGL (for OpenGL backend)

### Optional Dependencies

- PkgConfig (for dependency detection)
- Doxygen (for documentation generation)

## Testing

Run the test suite:

```bash
cd build
make test
```

Or run individual test executables:

```bash
./tests/ui_framework_tests
./tests/test_widgets_only
./tests/test_themes_only
./tests/test_accessibility_only
```

## Tools

The framework includes several development tools:

### UI Demo
```bash
./tools/ui_demo
```
Demonstrates basic UI framework functionality with various widgets and themes.

### Theme Editor
```bash
./tools/theme_editor
```
Interactive tool for creating and testing custom themes.

### Accessibility Test
```bash
./tools/accessibility_test
```
Comprehensive test of accessibility features including screen reader functionality.

## API Reference

### Core Framework

- `ui_framework_init(backend)` - Initialize the framework with graphics backend
- `ui_framework_cleanup()` - Clean up framework resources
- `ui_context_create(width, height)` - Create a UI context
- `ui_context_destroy(context)` - Destroy a UI context
- `ui_context_render(context)` - Render the UI context

### Widget Management

- `ui_widget_create(type)` - Create a widget of specified type
- `ui_widget_destroy(widget)` - Destroy a widget
- `ui_widget_set_bounds(widget, bounds)` - Set widget position and size
- `ui_widget_set_visible(widget, visible)` - Set widget visibility
- `ui_widget_set_enabled(widget, enabled)` - Set widget enabled state
- `ui_widget_add_child(parent, child)` - Add child widget to parent

### Material Components

- `ui_button_create(text)` - Create a Material Design button
- `ui_button_set_style(button, style)` - Set button style
- `ui_card_create()` - Create a Material Design card
- `ui_card_set_elevation(card, elevation)` - Set card elevation
- `ui_text_field_create(hint)` - Create a Material Design text field

### Theming

- `ui_theme_create(type)` - Create a theme (light, dark, or auto)
- `ui_theme_destroy(theme)` - Destroy a theme
- `ui_theme_apply(context, theme)` - Apply theme to context
- `ui_theme_get_color(theme, name)` - Get theme color
- `ui_theme_set_color(theme, name, color)` - Set theme color

### Accessibility

- `ui_accessibility_init()` - Initialize accessibility system
- `ui_accessibility_cleanup()` - Clean up accessibility system
- `ui_accessibility_announce(text)` - Make screen reader announcement
- `ui_widget_set_accessibility_label(widget, label)` - Set accessibility label
- `ui_widget_set_accessibility_hint(widget, hint)` - Set accessibility hint
- `ui_accessibility_is_screen_reader_enabled()` - Check screen reader status

### Layout

- `ui_layout_linear(container, vertical)` - Set linear layout
- `ui_layout_grid(container, columns, rows)` - Set grid layout
- `ui_layout_flex(container)` - Set flex layout

## Contributing

1. Follow the existing code style and conventions
2. Add tests for new features
3. Update documentation for API changes
4. Ensure accessibility compliance for new components
5. Test with both graphics backends (Vulkan and OpenGL ES)

## License

This project is licensed under the GPL v3 License - see the LICENSE file for details.

## Roadmap

### Version 1.1
- [ ] Animation system with Material Motion
- [ ] Advanced text rendering with font loading
- [ ] Gesture recognition system
- [ ] Performance profiling tools

### Version 1.2
- [ ] Custom shader support
- [ ] 3D widget transformations
- [ ] Advanced accessibility features
- [ ] Internationalization support

### Version 2.0
- [ ] Web-based UI inspector
- [ ] Hot reload for development
- [ ] Advanced layout algorithms
- [ ] Plugin system for custom components