# OAOS Settings Application

The OAOS Settings application provides a comprehensive interface for managing system settings, privacy controls, network configuration, and device preferences.

## Features

### Privacy Controls
- **Location Services**: Control which apps can access device location
- **Analytics & Diagnostics**: Manage anonymous usage data collection
- **Crash Reporting**: Configure crash report submission
- **Ad Tracking**: Control personalized advertisement tracking
- **Permission Manager**: Granular control over app permissions
- **Privacy Dashboard**: View recent data access by applications

### Security Settings
- **Screen Lock**: Configure device lock settings
- **Biometric Authentication**: Fingerprint and face unlock
- **App Verification**: Malware scanning for installed apps
- **Auto Lock Timeout**: Automatic screen lock timing

### Network & Internet
- **Wi-Fi Management**: Connect to and manage Wi-Fi networks
- **Mobile Data**: Control cellular data usage
- **VPN Configuration**: Set up and manage VPN connections
- **DNS Settings**: Configure DNS servers and DNS-over-HTTPS

### Display Settings
- **Brightness Control**: Adjust screen brightness
- **Dark Mode**: Toggle between light and dark themes
- **Font Size**: Adjust text size for accessibility
- **Auto Rotate**: Control screen rotation behavior

### Sound Settings
- **Volume Controls**: Separate controls for media, ring, and notification volumes
- **Vibration**: Configure haptic feedback
- **Notification Sounds**: Manage notification audio

### Accessibility
- **Screen Reader**: Text-to-speech functionality
- **High Contrast**: Enhanced text visibility
- **Large Text**: Accessibility text sizing
- **Touch Assistance**: Enhanced touch interaction support

### Developer Options
- **USB Debugging**: Enable development debugging
- **Performance Monitoring**: FPS overlay and performance metrics
- **Strict Mode**: Highlight performance issues
- **Mock Location**: Allow fake GPS coordinates

### Backup & Restore
- **Automatic Backup**: Scheduled device backups
- **Manual Backup**: On-demand backup creation
- **Cloud Integration**: Secure cloud backup storage
- **Selective Restore**: Choose what to restore from backups

### System Information
- **Device Details**: Hardware and software information
- **System Version**: Current OS version and build
- **Security Patches**: Latest security update information
- **Storage Usage**: Device storage statistics

## Architecture

The settings application follows a modular architecture:

```
SettingsApp
├── SettingsManager (Core settings storage and retrieval)
├── PrivacyManager (Privacy controls and permission management)
├── NetworkManager (Network configuration and connectivity)
└── BackupManager (Backup and restore functionality)
```

### Core Components

- **SettingsCore**: Main application lifecycle management
- **SettingsManager**: Persistent settings storage with JSON backend
- **UI Framework Integration**: Modern Material Design 3 interface
- **System Service Integration**: Direct integration with OAOS system services

### Privacy-First Design

- All settings default to privacy-preserving values
- Explicit user consent required for data collection
- Granular permission controls for all applications
- Real-time monitoring of data access
- Transparent privacy dashboard

## Building

The settings application is built as part of the OAOS system:

```bash
mkdir build && cd build
cmake ..
make oaos_settings
```

## Testing

Run the test suite:

```bash
cd build
make test_oaos_settings
./tests/test_oaos_settings
```

## Usage

Launch the settings application:

```bash
./oaos_settings
```

The application provides both a graphical interface and command-line options for automation and scripting.

## Configuration

Settings are stored in `/data/system/settings.json` with the following structure:

```json
{
  "privacy.location_enabled": "false",
  "privacy.analytics_enabled": "false",
  "security.screen_lock_enabled": "true",
  "network.wifi_enabled": "true",
  "display.dark_mode": "false"
}
```

## Integration

The settings application integrates with:

- **Privacy Manager Service**: For permission enforcement
- **Security Manager Service**: For security policy management
- **Network Manager Service**: For connectivity configuration
- **Update Manager Service**: For system update preferences
- **UI Framework**: For consistent user interface
- **HAL Layer**: For hardware-specific settings

## Requirements Compliance

This implementation addresses the following requirements:

- **Requirement 1.2**: Granular privacy controls with detailed permission dialogs
- **Requirement 4.1**: User control over system updates and modifications
- **Requirement 7.2**: Backup and restore functionality with encryption
- **Requirement 6.1**: Security features including screen lock and app verification
- **Requirement 5.2**: Responsive performance with optimized UI

## Security Considerations

- Settings are validated before application
- Sensitive settings require authentication
- All network communications use encryption
- Backup data is encrypted with user-controlled keys
- Permission changes are logged for audit purposes