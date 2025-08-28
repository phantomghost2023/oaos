# OAOS System Launcher

The OAOS System Launcher is a modern, customizable home screen and application launcher designed for the Open Android OS. It provides a comprehensive user interface for managing applications, widgets, and system settings with full accessibility support and gesture navigation.

## Features

### Home Screen
- **Customizable Grid Layout**: Configurable grid size for app shortcuts and widgets
- **Widget Support**: Built-in widgets for clock, weather, battery, and system status
- **Wallpaper Management**: Support for custom wallpapers with dynamic themes
- **Gesture Navigation**: Intuitive gestures for quick access to features
- **Accessibility First**: Full screen reader support and keyboard navigation

### Application Management
- **App Discovery**: Automatic detection of installed applications
- **Smart Search**: Intelligent search with keyword matching and usage-based ranking
- **Category Organization**: Automatic categorization with manual override
- **Usage Statistics**: Track app usage patterns and provide quick access to frequently used apps
- **Quick Launch**: Customizable dock for favorite applications

### Widget System
- **Built-in Widgets**: Clock, weather, battery, network status, and calendar widgets
- **Resizable Widgets**: Support for different widget sizes and layouts
- **Live Updates**: Real-time data updates for dynamic widgets
- **Custom Widgets**: Extensible architecture for third-party widgets

### Accessibility Features
- **Screen Reader**: Built-in TalkBack-compatible screen reader
- **High Contrast**: Support for high contrast themes
- **Large Text**: Scalable text and icons for better readability
- **Voice Navigation**: Voice commands for hands-free operation
- **Focus Management**: Logical focus order for keyboard navigation

## Architecture

```
┌─────────────────────────────────────────┐
│            Launcher UI                  │
├─────────────────────────────────────────┤
│  Home Screen │ App Drawer │ Widgets    │
├─────────────────────────────────────────┤
│         Application Manager             │
├─────────────────────────────────────────┤
│    Gesture Handler │ Accessibility     │
├─────────────────────────────────────────┤
│           UI Framework                  │
├─────────────────────────────────────────┤
│          System Services                │
└─────────────────────────────────────────┘
```

## Quick Start

### Basic Usage

```c
#include "oaos/launcher.h"

int main() {
    // Configure launcher
    launcher_config_t config = {};
    config.grid_columns = 4;
    config.grid_rows = 6;
    config.enable_widgets = true;
    config.enable_gestures = true;
    strcpy(config.wallpaper_path, "/usr/share/wallpapers/default.png");
    strcpy(config.theme_name, "material");
    config.dark_mode = false;
    
    // Initialize launcher
    launcher_context_t* context;
    if (launcher_init(&config, &context) != 0) {
        return 1;
    }
    
    // Register event handlers
    launcher_register_event_callback(context, event_handler, NULL);
    launcher_register_gesture_handler(context, gesture_handler, NULL);
    
    // Run launcher
    launcher_run(context);
    
    // Cleanup
    launcher_cleanup(context);
    return 0;
}
```

### Adding Widgets

```c
// Add clock widget
launcher_add_widget(context, "clock", 0, 0);

// Add weather widget
launcher_add_widget(context, "weather", 2, 0);

// Move widget
launcher_move_widget(context, "clock", 1, 1);

// Remove widget
launcher_remove_widget(context, "weather");
```

### Theme Management

```c
// Set wallpaper
launcher_set_wallpaper(context, "/path/to/wallpaper.png");

// Change theme
launcher_set_theme(context, "dark");
launcher_set_dark_mode(context, true);

// Get current theme
char theme_name[128];
launcher_get_theme(context, theme_name, sizeof(theme_name));
```

### Application Search

```c
// Search for applications
app_info_t results[10];
size_t result_count = 10;
launcher_search_apps(context, "settings", results, &result_count);

// Launch application
launcher_launch_app(context, "com.android.settings");

// Get most used apps
app_info_t most_used[5];
size_t app_count = 5;
launcher_get_most_used_apps(context, most_used, &app_count, 5);
```

## Configuration

### Launcher Configuration

```c
typedef struct {
    uint32_t grid_columns;        // Home screen grid columns (default: 4)
    uint32_t grid_rows;           // Home screen grid rows (default: 6)
    bool enable_widgets;          // Enable widget support (default: true)
    bool enable_gestures;         // Enable gesture navigation (default: true)
    bool enable_search;           // Enable app search (default: true)
    bool enable_categories;       // Enable app categories (default: true)
    char wallpaper_path[512];     // Path to wallpaper image
    char theme_name[128];         // Theme name (material, dark, etc.)
    bool dark_mode;               // Enable dark mode (default: false)
    uint32_t icon_size;           // Icon size in pixels (default: 64)
    uint32_t animation_duration;  // Animation duration in ms (default: 300)
} launcher_config_t;
```

### Environment Variables

- `OAOS_LAUNCHER_CONFIG`: Path to launcher configuration file
- `OAOS_LAUNCHER_WALLPAPERS`: Directory containing wallpaper images
- `OAOS_LAUNCHER_WIDGETS`: Directory containing widget definitions
- `OAOS_LAUNCHER_THEMES`: Directory containing theme definitions

## Widgets

### Built-in Widgets

#### Clock Widget
- Displays current time and date
- Configurable 12/24 hour format
- Optional seconds display
- Timezone support

#### Weather Widget
- Current weather conditions
- Temperature and humidity
- Weather forecast
- Location-based updates

#### Battery Widget
- Battery level indicator
- Charging status
- Power usage statistics
- Battery health information

#### Network Widget
- WiFi signal strength
- Mobile data status
- Network speed indicator
- Connection type display

### Custom Widgets

Widgets are defined using JSON configuration files:

```json
{
  "id": "custom_widget",
  "name": "Custom Widget",
  "description": "A custom widget example",
  "size": {
    "width": 2,
    "height": 1,
    "resizable": true
  },
  "update_interval": 60000,
  "permissions": ["network", "location"],
  "implementation": "libcustom_widget.so"
}
```

## Gestures

### Supported Gestures

- **Swipe Up**: Open app drawer
- **Swipe Down**: Open notification panel
- **Swipe Left/Right**: Navigate between home screens
- **Pinch Out**: Enter overview mode
- **Pinch In**: Exit overview mode
- **Double Tap**: Quick action (configurable)
- **Long Press**: Enter edit mode

### Gesture Configuration

```c
// Enable specific gestures
launcher_enable_gesture(context, GESTURE_SWIPE_UP, true);
launcher_enable_gesture(context, GESTURE_PINCH_OUT, false);

// Register gesture handler
launcher_register_gesture_handler(context, gesture_callback, user_data);
```

## Accessibility

### Screen Reader Support

The launcher includes comprehensive screen reader support:

```c
// Enable accessibility
launcher_enable_accessibility(context, true);

// Check if screen reader is active
bool enabled = launcher_is_accessibility_enabled(context);

// Make announcements
launcher_announce_app_focus(context, "com.android.settings");
```

### Accessibility Features

- **Focus Management**: Logical tab order for keyboard navigation
- **High Contrast**: Automatic theme switching for better visibility
- **Large Text**: Scalable UI elements for better readability
- **Voice Commands**: Hands-free operation support
- **Haptic Feedback**: Tactile feedback for touch interactions

## Building

### Prerequisites

- CMake 3.16 or later
- C++17 compatible compiler
- OAOS UI Framework
- OAOS Native API
- System service libraries

### Build Commands

```bash
mkdir build
cd build
cmake ..
make -j$(nproc)
```

### Installation

```bash
sudo make install
```

This installs:
- `/usr/bin/oaos-launcher` - Main launcher executable
- `/usr/share/oaos-launcher/` - Resources and assets
- `/usr/share/applications/oaos-launcher.desktop` - Desktop entry

## Testing

Run the test suite:

```bash
cd build
make test
```

Or run individual tests:

```bash
./tests/launcher_tests
./tests/test_launcher_only
./tests/test_widgets_only
```

## Usage

### Command Line Options

```bash
oaos-launcher [options]

Options:
  --debug         Enable debug mode with verbose logging
  --accessibility Enable accessibility features on startup
  --config FILE   Use custom configuration file
  --wallpaper DIR Set wallpaper directory
  --theme NAME    Set initial theme
  --help          Show help message
```

### Configuration Files

The launcher uses configuration files in `~/.config/oaos-launcher/`:

- `launcher.conf` - Main launcher settings
- `widgets.conf` - Widget configuration
- `shortcuts.conf` - Custom app shortcuts
- `usage_stats.txt` - Application usage statistics

## Development

### Adding Custom Widgets

1. Create widget implementation following the widget API
2. Define widget configuration in JSON format
3. Install widget library and configuration
4. Register widget with launcher

### Extending Gestures

1. Define new gesture types in `launcher.h`
2. Implement gesture recognition in `gesture_handler.cpp`
3. Add gesture handling in UI components
4. Update documentation and tests

### Theme Development

1. Create theme definition file
2. Define color schemes and assets
3. Implement theme application logic
4. Test with accessibility features

## API Reference

### Core Functions

- `launcher_init()` - Initialize launcher with configuration
- `launcher_run()` - Start launcher main loop
- `launcher_cleanup()` - Clean up launcher resources

### Application Management

- `launcher_get_installed_apps()` - Get list of installed applications
- `launcher_launch_app()` - Launch application by package name
- `launcher_search_apps()` - Search applications by query
- `launcher_get_app_info()` - Get detailed application information

### Widget Management

- `launcher_add_widget()` - Add widget to home screen
- `launcher_remove_widget()` - Remove widget from home screen
- `launcher_move_widget()` - Move widget to new position
- `launcher_resize_widget()` - Resize widget dimensions

### Theme and Appearance

- `launcher_set_wallpaper()` - Set home screen wallpaper
- `launcher_set_theme()` - Change launcher theme
- `launcher_set_dark_mode()` - Toggle dark mode
- `launcher_set_grid_size()` - Configure home screen grid

### Event Handling

- `launcher_register_event_callback()` - Register for launcher events
- `launcher_register_gesture_handler()` - Register gesture handler
- `launcher_enable_gesture()` - Enable/disable specific gestures

## Performance

### Optimization Features

- **Lazy Loading**: Applications and widgets loaded on demand
- **Efficient Rendering**: Hardware-accelerated graphics with minimal redraws
- **Memory Management**: Automatic cleanup of unused resources
- **Background Processing**: Non-blocking operations for smooth UI

### Performance Monitoring

The launcher includes built-in performance monitoring:

- Frame rate tracking
- Memory usage monitoring
- Battery impact measurement
- Touch response time analysis

## Security

### Privacy Protection

- **Permission Management**: Granular control over widget permissions
- **Data Isolation**: Secure separation between widgets and applications
- **Usage Analytics**: Optional and user-controlled usage statistics
- **Secure Storage**: Encrypted storage for sensitive configuration data

### Security Features

- **Code Signing**: Verification of widget and theme packages
- **Sandboxing**: Isolated execution environment for custom widgets
- **Access Control**: Permission-based access to system resources
- **Audit Logging**: Security event logging and monitoring

## Troubleshooting

### Common Issues

**Launcher won't start**
- Check system dependencies are installed
- Verify UI framework initialization
- Check log files in `~/.local/share/oaos-launcher/logs/`

**Widgets not loading**
- Verify widget permissions
- Check widget configuration files
- Ensure widget libraries are installed

**Poor performance**
- Disable unnecessary widgets
- Reduce animation duration
- Check system resource usage

**Accessibility issues**
- Enable accessibility in system settings
- Verify screen reader configuration
- Check focus order and labels

## Contributing

1. Follow the existing code style and conventions
2. Add comprehensive tests for new features
3. Update documentation for API changes
4. Ensure accessibility compliance
5. Test with multiple themes and configurations

## License

This project is licensed under the GPL v3 License - see the LICENSE file for details.

## Roadmap

### Version 1.1
- [ ] Advanced widget system with third-party support
- [ ] Voice command integration
- [ ] Enhanced gesture recognition
- [ ] Performance optimizations

### Version 1.2
- [ ] Cloud synchronization for settings
- [ ] Advanced theming engine
- [ ] Plugin architecture
- [ ] Multi-user support

### Version 2.0
- [ ] AI-powered app suggestions
- [ ] Advanced accessibility features
- [ ] Cross-device synchronization
- [ ] Enhanced security features