# OAOS Package Manager

A comprehensive application package manager for OAOS that handles APK installation, multiple app store support, signature verification, and secure sideloading.

## Overview

The OAOS Package Manager provides:

- **APK Installation**: Parse and install Android APK files
- **Multiple App Stores**: Support for F-Droid, Aurora Store, and custom repositories
- **Signature Verification**: Cryptographic verification of application signatures
- **Sideloading Support**: Secure installation from unknown sources with warnings
- **Automatic Updates**: Background updates with user control
- **Package Management**: Install, uninstall, enable, disable applications

## Features

### APK Processing
- APK parsing and manifest extraction
- Signature verification and trust validation
- Permission analysis and user consent
- Installation progress tracking
- Rollback support for failed installations

### App Store Integration
- Multiple repository support (F-Droid, Aurora Store, custom)
- Catalog caching and synchronization
- Package search and discovery
- Automatic dependency resolution
- Store priority and trust management

### Security Features
- Cryptographic signature verification
- Sandboxed installation process
- Sideloading controls with security warnings
- Malware scanning integration
- Permission enforcement

### Package Management
- Install, uninstall, update operations
- Package state management (enabled/disabled)
- System vs user application distinction
- Storage usage tracking
- Backup and restore capabilities

## Architecture

```
┌─────────────────┐    ┌─────────────────┐
│   CLI Tools     │    │   System Apps   │
│ - installer     │    │ - settings      │
│ - store_mgr     │    │ - launcher      │
└─────────┬───────┘    └─────────┬───────┘
          │                      │
          └──────────┬───────────┘
                     │
          ┌─────────────────────┐
          │  Package Manager    │
          │     Core API        │
          └─────────┬───────────┘
                    │
    ┌───────────────┼───────────────┐
    │               │               │
┌───▼────┐    ┌────▼────┐    ┌────▼────┐
│APK     │    │App Store│    │Security │
│Parser  │    │Manager  │    │Manager  │
└────────┘    └─────────┘    └─────────┘
```

## Building

### Prerequisites
- CMake 3.16 or later
- GCC or Clang with C11 support
- libzip (APK parsing)
- OpenSSL (signature verification)
- libcurl (app store downloads)
- json-c (catalog parsing)

### Build Steps
```bash
mkdir build
cd build
cmake ..
make
```

### Install
```bash
sudo make install
```

## Usage

### Package Installation
```bash
# Install APK from file
package_installer install app.apk

# Install from app store
package_installer install-store com.example.app F-Droid

# List installed packages
package_installer list

# Get package information
package_installer info com.example.app

# Uninstall package
package_installer uninstall com.example.app
```

### App Store Management
```bash
# List configured stores
store_manager list

# Add new app store
store_manager add "Custom Store" "https://example.com/repo" --trusted

# Update store catalogs
store_manager update-all

# Search for packages
store_manager search "calculator" F-Droid

# List available packages
store_manager available F-Droid
```

### Sideloading
```bash
# Enable sideloading
package_installer --enable-sideload sideload untrusted.apk

# Disable sideloading
package_installer --disable-sideload
```

## API Usage

### Basic Package Management
```c
#include <oaos/package_manager.h>

int main() {
    // Initialize package manager
    if (oaos_package_manager_init() != OAOS_PKG_SUCCESS) {
        return 1;
    }
    
    // Install package with progress callback
    int result = oaos_package_install("app.apk", progress_callback, NULL);
    
    // List installed packages
    oaos_package_info_t* packages;
    int count;
    oaos_package_list_installed(&packages, &count);
    
    // Cleanup
    oaos_package_list_free(packages, count);
    oaos_package_manager_cleanup();
    return 0;
}
```

### APK Analysis
```c
// Parse APK file
oaos_install_info_t* info;
if (oaos_apk_parse("app.apk", &info) == OAOS_PKG_SUCCESS) {
    printf("Package: %s\n", info->package_info.package_name);
    printf("Version: %s\n", info->package_info.version_name);
    printf("Signature valid: %s\n", info->signature.is_valid ? "Yes" : "No");
    
    oaos_install_info_free(info);
}
```

### App Store Integration
```c
// Add app store
oaos_app_store_t store = {
    .name = "F-Droid",
    .url = "https://f-droid.org/repo",
    .enabled = true,
    .trusted = true,
    .priority = 1
};
oaos_store_add(&store);

// Search packages
oaos_package_info_t* results;
int count;
oaos_package_search("calculator", "F-Droid", &results, &count);
```

## Configuration

Configuration file: `/etc/oaos/package_manager.conf`

Key settings:
- `allow_sideloading`: Enable/disable sideloading
- `auto_update_enabled`: Enable automatic updates
- `signature_verification`: Require signature verification
- `trusted_stores`: List of trusted app stores

## Security

### Signature Verification
- All APKs are cryptographically verified
- Signature trust chain validation
- Certificate revocation checking
- Developer identity verification

### Sideloading Protection
- Disabled by default
- Security warnings for unknown sources
- User consent required
- Malware scanning integration

### Sandboxing
- Isolated installation process
- Limited file system access
- Network restrictions during installation
- Privilege separation

## App Store Support

### Supported Stores
- **F-Droid**: Open-source application repository
- **Aurora Store**: Google Play Store alternative
- **Custom Repositories**: Self-hosted app stores

### Store Features
- Catalog synchronization
- Package metadata caching
- Automatic updates
- Priority-based selection
- Trust management

## Error Handling

### Common Error Codes
- `OAOS_PKG_ERROR_INVALID_APK`: Malformed APK file
- `OAOS_PKG_ERROR_SIGNATURE`: Signature verification failed
- `OAOS_PKG_ERROR_PERMISSIONS`: Insufficient permissions
- `OAOS_PKG_ERROR_STORAGE`: Insufficient storage space
- `OAOS_PKG_ERROR_NETWORK`: Network connectivity issues

### Recovery Mechanisms
- Automatic rollback on installation failure
- Cached package restoration
- Integrity verification and repair
- Safe mode installation

## Performance

### Optimization Features
- Incremental APK parsing
- Parallel downloads
- Delta updates
- Catalog caching
- Background processing

### Resource Management
- Memory-efficient APK processing
- Disk space monitoring
- Network bandwidth limiting
- CPU usage throttling

## Development

### API Documentation
See `include/oaos/package_manager.h` for complete API reference.

### Testing
```bash
make test
```

### Debugging
Enable debug logging:
```bash
export OAOS_PKG_DEBUG=1
package_installer install app.apk
```

## Integration

### System Services
- Privacy Manager: Permission requests
- Security Manager: Malware scanning
- Update Manager: System updates
- ART Runtime: APK execution

### File System Layout
- `/data/app/`: User applications
- `/system/app/`: System applications
- `/var/lib/oaos/`: Package database
- `/var/cache/oaos/stores/`: Store catalogs

## Contributing

1. Fork the repository
2. Create a feature branch
3. Add tests for new functionality
4. Submit a pull request

## License

GPL v3 - See LICENSE file for details.

## Support

- Documentation: `/usr/share/doc/oaos-package-manager/`
- Issues: Report via project issue tracker
- Community: OAOS development forums