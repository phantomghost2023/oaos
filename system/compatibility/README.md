# Open Android OS Android Compatibility Layer

The Android Compatibility Layer provides comprehensive support for running Android applications on the Open Android OS through Android Runtime (ART) integration, application sandboxing, and performance optimization.

## Features

### Android Runtime (ART) Integration (Requirement 3.1)
- **APK execution support** through native ART runtime integration
- **DEX to OAT compilation** for optimized performance
- **Android API compatibility** supporting Android 14 (API level 34)
- **Native library support** for ARM64 and x86_64 architectures
- **Profile-guided optimization** for improved app startup times

### Application Sandboxing (Requirement 3.2)
- **SELinux-based sandboxing** preventing unauthorized system access
- **UID/GID isolation** with unique identifiers for each application
- **Filesystem access control** restricting apps to designated directories
- **Resource limits** for memory, CPU, network, and storage usage
- **Permission enforcement** based on AndroidManifest.xml declarations

### APK Installation and Verification
- **APK parsing** with AndroidManifest.xml extraction
- **Digital signature verification** ensuring package authenticity
- **Permission analysis** and user consent management
- **Multiple installation types** (user, system, privileged)
- **Automatic optimization** during installation process

### Performance Optimization Layer
- **Ahead-of-time (AOT) compilation** reducing runtime overhead
- **Memory management optimization** for mobile device constraints
- **Garbage collection tuning** for better responsiveness
- **Background process management** preserving battery life
- **Native code optimization** for ARM64 architecture

## Architecture

### Service Components

```
ART Integration Service
├── APK Manager
│   ├── Package Parser
│   ├── Signature Verifier
│   └── Installation Engine
├── ART Runtime
│   ├── DEX Compiler
│   ├── OAT Generator
│   └── Class Loader
├── Sandbox Manager
│   ├── SELinux Policy Engine
│   ├── UID/GID Manager
│   └── Resource Controller
├── Process Manager
│   ├── App Launcher
│   ├── Lifecycle Manager
│   └── Performance Monitor
└── Security Integration
    ├── Permission Enforcer
    ├── Access Controller
    └── Audit Logger
```

### Client Library

The `liboaos_art` library provides a C API for applications to interact with the ART Integration service:

- **APK management** with installation, uninstallation, and updates
- **Application launching** with activity and intent support
- **Process monitoring** with resource usage tracking
- **Sandbox configuration** with custom security profiles

## API Reference

### Core Functions

```c
// Install APK package
int oaos_art_install_apk(const char* apk_path, 
                        const char* package_name,
                        oaos_install_type_t install_type);

// Launch Android application
int oaos_art_launch_app(const char* package_name, 
                       const char* activity_name,
                       pid_t* pid);

// List installed packages
int oaos_art_list_packages(oaos_apk_package_t* packages, uint32_t max_packages);

// Create application sandbox
int oaos_art_get_default_sandbox_profile(oaos_install_type_t install_type,
                                        oaos_sandbox_profile_t* profile);

// Get ART integration status
int oaos_art_get_status(oaos_art_context_t* status);
```

### Data Structures

```c
// APK package information
typedef struct {
    char package_name[256];
    char version_name[64];
    int version_code;
    char apk_path[512];
    char data_dir[512];
    oaos_app_permissions_t permissions;
    oaos_sandbox_profile_t sandbox_profile;
    time_t installed_time;
    uint32_t uid;
    uint32_t gid;
    oaos_install_type_t install_type;
} oaos_apk_package_t;

// Android process information
typedef struct {
    pid_t pid;
    char package_name[256];
    char process_name[256];
    char activity_name[256];
    uint32_t uid;
    uint32_t gid;
    time_t started_time;
    oaos_app_state_t state;
    uint64_t memory_usage_kb;
    uint32_t cpu_usage_percent;
} oaos_android_process_t;

// Application permissions
typedef struct {
    uint32_t internet;
    uint32_t read_external_storage;
    uint32_t write_external_storage;
    uint32_t camera;
    uint32_t microphone;
    uint32_t location;
    uint32_t contacts;
    uint32_t phone;
    uint32_t sms;
    // ... additional permissions
} oaos_app_permissions_t;
```

## Building

### Prerequisites

- CMake 3.16 or later
- GCC or Clang compiler
- OpenSSL development libraries
- Android Runtime (ART) libraries
- SELinux development libraries
- zlib and expat libraries

### Build Commands

```bash
# Build the compatibility layer
mkdir build
cd build
cmake ..
make

# Run tests
make test

# Install
sudo make install
```

### Build Options

```bash
# Debug build with ART debugging
cmake -DCMAKE_BUILD_TYPE=Debug -DART_DEBUG=ON ..

# Release build with optimizations
cmake -DCMAKE_BUILD_TYPE=Release ..

# Disable specific features
cmake -DWITH_SELINUX=OFF -DWITH_OPTIMIZATION=OFF ..
```

## Installation

### System Service

The ART Integration service runs as a system service:

```bash
# Install service file
sudo cp art_integration.service /etc/systemd/system/
sudo systemctl daemon-reload

# Enable and start service
sudo systemctl enable art_integration
sudo systemctl start art_integration

# Check status
sudo systemctl status art_integration
```

### Android Runtime Setup

The ART runtime requires specific system directories and libraries:

```bash
# Create Android system directories
sudo mkdir -p /system/{framework,lib64,bin}
sudo mkdir -p /data/{dalvik-cache,data}
sudo mkdir -p /apex/com.android.{runtime,tzdata}

# Install ART libraries (from Android source or prebuilt)
sudo cp libart.so libartbase.so /system/lib64/
sudo cp core-oj.jar core-libart.jar /system/framework/
```

### Configuration

Configuration files are located in `/etc/oaos/compatibility/`:

- `art.conf` - ART runtime configuration
- `sandbox.conf` - Default sandbox profiles
- `permissions.conf` - Permission mappings

## Usage

### Command Line Tools

#### APK Installer

```bash
# Install user application
apk_installer app.apk

# Install system application
apk_installer --type system system_app.apk

# Install with verbose output
apk_installer --verbose --replace app.apk
```

#### Android Launcher

```bash
# List installed packages
android_launcher --list

# Launch application
android_launcher com.example.app MainActivity

# Stop application
android_launcher --stop com.example.app

# Show package information
android_launcher --info com.example.app
```

### Programming Examples

#### Basic APK Installation

```c
#include "oaos/art_integration.h"

int main() {
    // Initialize ART integration
    if (oaos_art_init() != 0) {
        fprintf(stderr, "Failed to connect to ART Integration\n");
        return 1;
    }
    
    // Install APK package (Requirement 3.1)
    const char* apk_path = "/tmp/app.apk";
    const char* package_name = "com.example.app";
    
    if (oaos_art_install_apk(apk_path, package_name, OAOS_INSTALL_TYPE_USER) == 0) {
        printf("APK installed successfully with sandboxing (Requirement 3.2)\n");
        
        // Launch the application
        pid_t pid;
        if (oaos_art_launch_app(package_name, "MainActivity", &pid) == 0) {
            printf("Application launched with PID: %d\n", pid);
        }
    }
    
    oaos_art_cleanup();
    return 0;
}
```

#### Application Monitoring

```c
#include "oaos/art_integration.h"

int main() {
    oaos_art_init();
    
    // List installed packages
    oaos_apk_package_t packages[100];
    int count = oaos_art_list_packages(packages, 100);
    
    printf("Installed packages: %d\n", count);
    for (int i = 0; i < count; i++) {
        printf("- %s (%s)\n", packages[i].package_name, packages[i].version_name);
        printf("  UID: %u, Sandbox: %s\n", packages[i].uid,
               packages[i].sandbox_profile.filesystem_access ? "Full" : "Restricted");
    }
    
    // List running processes
    oaos_android_process_t processes[200];
    count = oaos_art_list_processes(processes, 200);
    
    printf("\nRunning processes: %d\n", count);
    for (int i = 0; i < count; i++) {
        char memory_str[64];
        oaos_art_format_memory(processes[i].memory_usage_kb, memory_str, sizeof(memory_str));
        printf("- PID %d: %s (%s, %u%% CPU)\n", 
               processes[i].pid, processes[i].package_name, 
               memory_str, processes[i].cpu_usage_percent);
    }
    
    oaos_art_cleanup();
    return 0;
}
```

#### Custom Sandbox Configuration

```c
#include "oaos/art_integration.h"

int main() {
    oaos_art_init();
    
    // Get default sandbox profile for user apps
    oaos_sandbox_profile_t profile;
    oaos_art_get_default_sandbox_profile(OAOS_INSTALL_TYPE_USER, &profile);
    
    // Customize sandbox restrictions (Requirement 3.2)
    profile.memory_limit_mb = 256;      // Limit to 256MB
    profile.cpu_limit_percent = 20;     // Limit to 20% CPU
    profile.network_quota_mb = 50;      // 50MB network quota
    profile.storage_quota_mb = 512;     // 512MB storage quota
    
    // Set allowed paths
    strcpy(profile.allowed_paths[0], "/data/data/com.example.app");
    strcpy(profile.allowed_paths[1], "/sdcard/Android/data/com.example.app");
    
    // Set denied paths
    strcpy(profile.denied_paths[0], "/system");
    strcpy(profile.denied_paths[1], "/data/data");  // Other apps' data
    
    printf("Custom sandbox profile configured:\n");
    printf("- Memory limit: %u MB\n", profile.memory_limit_mb);
    printf("- CPU limit: %u%%\n", profile.cpu_limit_percent);
    printf("- Network access: %s\n", profile.network_access ? "Allowed" : "Denied");
    printf("- Filesystem access: %s\n", profile.filesystem_access ? "Full" : "Restricted");
    
    oaos_art_cleanup();
    return 0;
}
```

## Requirements Implementation

### Requirement 3.1: APK Execution Support
> "WHEN the OS is installed THEN it SHALL support running Android APK files through a compatibility layer"

**Implementation:**
- ✅ **ART runtime integration** with native Android Runtime support
- ✅ **APK installation system** with package parsing and verification
- ✅ **Application launching** through ART with activity and intent support
- ✅ **Android API compatibility** supporting Android 14 (API level 34)
- ✅ **DEX to OAT compilation** for optimized performance
- ✅ **Native library support** for ARM64 and x86_64 architectures

### Requirement 3.2: Application Sandboxing
> "WHEN an APK is installed THEN the system SHALL sandbox the application to prevent unauthorized access to system resources"

**Implementation:**
- ✅ **SELinux-based sandboxing** with custom security policies
- ✅ **UID/GID isolation** with unique identifiers for each application
- ✅ **Filesystem access control** restricting apps to designated directories
- ✅ **Resource limits** for memory, CPU, network, and storage usage
- ✅ **Permission enforcement** based on AndroidManifest.xml declarations
- ✅ **Process isolation** preventing inter-app communication without permission

## Security Considerations

### Application Isolation
- **Process separation** with unique UID/GID for each application
- **SELinux policies** enforcing mandatory access controls
- **Filesystem restrictions** limiting access to app-specific directories
- **Network controls** based on declared permissions
- **IPC restrictions** preventing unauthorized inter-app communication

### Permission System
- **Runtime permissions** requiring user consent for sensitive operations
- **Permission groups** organizing related permissions logically
- **Granular controls** allowing fine-tuned access management
- **Audit logging** tracking all permission-related activities
- **Integration** with OAOS Privacy Manager for consent tracking

### Resource Protection
- **Memory limits** preventing applications from consuming excessive RAM
- **CPU throttling** ensuring fair resource allocation
- **Storage quotas** limiting application data usage
- **Network quotas** controlling bandwidth consumption
- **Battery optimization** managing background process activity

## Performance Optimization

### ART Runtime Tuning
- **Ahead-of-time compilation** reducing runtime overhead
- **Profile-guided optimization** improving frequently-used code paths
- **Garbage collection tuning** minimizing pause times
- **Memory management** optimized for mobile device constraints
- **JIT compilation** for dynamic optimization

### Mobile-Specific Optimizations
- **Background process management** preserving battery life
- **Memory compression** reducing RAM usage
- **Thermal throttling** preventing device overheating
- **Power-aware scheduling** optimizing for battery efficiency
- **Storage optimization** minimizing disk I/O

## Testing

### Unit Tests

```bash
# Run all tests
./test_art_integration

# Run specific test categories
./test_art_integration --category=sandboxing
./test_art_integration --category=performance
```

### Integration Tests

```bash
# Test with real APK files
./test_art_integration_real

# Test sandbox enforcement
./test_sandbox_enforcement

# Performance benchmarks
./benchmark_art_performance
```

### Compatibility Tests

```bash
# Test Android API compatibility
./test_android_api_compat

# Test popular Android apps
./test_popular_apps

# Test edge cases
./test_edge_cases
```

## Troubleshooting

### Common Issues

#### Service Won't Start

```bash
# Check service status
sudo systemctl status art_integration

# Check logs
sudo journalctl -u art_integration

# Verify ART libraries
ls -la /system/lib64/libart*
```

#### APK Installation Failures

```bash
# Check APK file integrity
file app.apk

# Verify signature
apk_installer --verbose app.apk

# Check available space
df -h /data
```

#### Application Launch Issues

```bash
# Check package installation
android_launcher --list

# Verify permissions
android_launcher --info com.example.app

# Check process status
android_launcher --processes
```

### Debug Mode

Enable debug logging by setting environment variable:

```bash
export OAOS_ART_DEBUG=1
art_integration
```

### Log Files

- Service logs: `/var/log/oaos/art_integration.log`
- Application logs: `/data/data/<package>/logs/`
- System logs: `journalctl -u art_integration`

## Advanced Features

### Custom ART Configuration

The ART runtime can be configured for specific use cases:

```bash
# Edit ART configuration
sudo nano /etc/oaos/compatibility/art.conf

# Key settings:
# - Heap size limits
# - GC algorithm selection
# - Compilation thresholds
# - Debug options
```

### Performance Profiling

Built-in profiling tools for performance analysis:

```bash
# Profile application startup
art_manager --profile-startup com.example.app

# Memory usage analysis
art_manager --memory-profile com.example.app

# CPU usage monitoring
art_manager --cpu-profile com.example.app
```

### Security Auditing

Comprehensive security auditing capabilities:

```bash
# Audit application permissions
art_manager --audit-permissions com.example.app

# Check sandbox violations
art_manager --check-violations

# Generate security report
art_manager --security-report
```

## Contributing

### Development Setup

```bash
# Clone repository
git clone https://github.com/oaos/art-integration.git
cd art-integration

# Install development dependencies
sudo apt-get install cmake gcc libssl-dev libselinux1-dev

# Build in debug mode
mkdir build-debug
cd build-debug
cmake -DCMAKE_BUILD_TYPE=Debug -DART_DEBUG=ON ..
make
```

### Code Style

- Follow Android Open Source Project (AOSP) coding style
- Use meaningful variable and function names
- Add comprehensive comments for ART integration code
- Include unit tests for new functionality

### Submitting Changes

1. Create feature branch from main
2. Implement changes with tests
3. Ensure all tests pass
4. Test with real Android applications
5. Submit pull request with detailed description

## License

This project is licensed under the GPL v2 License - see the LICENSE file for details.

## Support

- Documentation: https://docs.oaos.org/compatibility
- Issues: https://github.com/oaos/art-integration/issues
- Discussions: https://github.com/oaos/art-integration/discussions
- Email: compatibility@oaos.org