# Open Android OS Update Manager

The Update Manager is a core system service that provides comprehensive update management for the Open Android OS, including delta updates, rollback mechanisms, staged rollouts, and user approval systems.

## Features

### Delta Update System
- **Binary diff algorithms** for efficient update packages
- **Compressed delta packages** reducing download sizes by 70-80%
- **Incremental updates** for faster deployment
- **Bandwidth optimization** for mobile and metered connections

### Rollback Mechanism (Requirement 4.2)
- **System snapshots** with full and incremental backup support
- **Automatic snapshot creation** before major updates
- **One-click rollback** to previous system states
- **Boot configuration management** for seamless recovery
- **A/B partition support** for atomic updates

### User Approval System (Requirement 4.1)
- **Update review interface** showing changes before installation
- **User consent required** for all system modifications
- **Staged rollout control** with user participation options
- **Maintenance window scheduling** for automatic updates
- **Critical update notifications** with user override options

### Staged Rollout System
- **Gradual deployment** to percentage of devices
- **Rollout monitoring** with success metrics
- **Automatic pause/resume** based on failure rates
- **Canary releases** for testing updates
- **Rollback triggers** for failed deployments

### Update Verification and Testing
- **Digital signature verification** for all update packages
- **Integrity checking** before and after installation
- **Compatibility validation** against current system
- **Automated testing** of critical system functions
- **Recovery mechanisms** for failed updates

## Architecture

### Service Components

```
Update Manager Service
├── Update Checker
│   ├── Server Communication
│   ├── Metadata Parser
│   └── Signature Verifier
├── Download Manager
│   ├── Delta Calculator
│   ├── Compression Handler
│   └── Progress Tracker
├── Snapshot Manager
│   ├── Filesystem Snapshots
│   ├── Partition Backup
│   └── Metadata Storage
├── Installation Engine
│   ├── Package Extractor
│   ├── File Replacer
│   └── Boot Configurator
└── Rollback System
    ├── State Restoration
    ├── Boot Recovery
    └── Verification Engine
```

### Client Library

The `libupdater` library provides a C API for applications to interact with the Update Manager service:

- **Asynchronous operations** for non-blocking updates
- **Progress monitoring** with real-time status updates
- **Event notifications** for update state changes
- **Thread-safe operations** for multi-threaded applications

## API Reference

### Core Functions

```c
// Check for available updates
int oaos_update_check_updates(oaos_update_package_t* updates, 
                             uint32_t max_updates,
                             uint32_t force_check);

// Download update package
int oaos_update_download(const char* package_id, const char* download_path);

// Install update with rollback support
int oaos_update_install(const char* package_id, const char* update_path,
                       uint32_t create_snapshot, char* snapshot_id);

// Rollback to previous snapshot
int oaos_update_rollback(const char* snapshot_id);

// Create system snapshot
int oaos_update_create_snapshot(const char* description, 
                               oaos_snapshot_type_t type,
                               char* snapshot_id);

// List available snapshots
int oaos_update_list_snapshots(oaos_system_snapshot_t* snapshots,
                              uint32_t max_snapshots);
```

### Data Structures

```c
// Update package information
typedef struct {
    char package_id[64];
    char version[32];
    char description[256];
    char changelog[1024];
    uint64_t size_bytes;
    char download_url[512];
    oaos_update_type_t type;
    oaos_update_priority_t priority;
    time_t release_date;
    uint32_t requires_reboot;
    uint32_t is_delta_update;
} oaos_update_package_t;

// System snapshot information
typedef struct {
    char snapshot_id[64];
    char description[256];
    time_t created;
    uint64_t size_bytes;
    oaos_snapshot_type_t type;
    char partition_info[512];
    uint32_t is_bootable;
    uint32_t is_current;
} oaos_system_snapshot_t;

// Update configuration
typedef struct {
    uint32_t auto_check_enabled;
    uint32_t auto_download_enabled;
    uint32_t auto_install_enabled;
    uint32_t check_interval_hours;
    uint32_t download_over_metered;
    uint32_t install_during_maintenance;
    uint32_t maintenance_start_hour;
    uint32_t maintenance_duration_hours;
    uint32_t max_snapshots;
    char update_server_url[512];
    char update_channel[32];
} oaos_update_config_t;
```

## Building

### Prerequisites

- CMake 3.16 or later
- GCC or Clang compiler
- OpenSSL development libraries
- Compression libraries (zlib, liblzma, bzip2)
- pthread library

### Build Commands

```bash
# Build the update library and service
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
# Debug build with additional logging
cmake -DCMAKE_BUILD_TYPE=Debug ..

# Release build with optimizations
cmake -DCMAKE_BUILD_TYPE=Release ..

# Disable specific compression support
cmake -DWITH_LZMA=OFF -DWITH_BZIP2=OFF ..
```

## Installation

### System Service

The Update Manager runs as a system service and should be started during boot:

```bash
# Install service file
sudo cp update_manager.service /etc/systemd/system/
sudo systemctl daemon-reload

# Enable and start service
sudo systemctl enable update_manager
sudo systemctl start update_manager

# Check status
sudo systemctl status update_manager
```

### Configuration

Configuration files are located in `/etc/oaos/update/`:

- `update.conf` - Main configuration file
- `channels.conf` - Update channel configuration
- `servers.conf` - Update server configuration

### Permissions

The Update Manager requires root privileges to:
- Modify system files and partitions
- Create and restore filesystem snapshots
- Update boot configuration
- Manage system services during updates

## Usage

### Command Line Tools

#### Update Checker

```bash
# Check for available updates
update_check

# Force check with verbose output
update_check --force --verbose

# Check specific channel
update_check --channel beta

# JSON output for scripting
update_check --json
```

#### Update Installer

```bash
# Install system update with snapshot
update_install --create-snapshot oaos-system-2024.1.1

# Download only (no installation)
update_install --download-only oaos-system-2024.1.1

# Force installation without prompts
update_install --yes --force oaos-system-2024.1.1
```

#### Update Rollback

```bash
# List available snapshots
update_rollback --list

# Rollback to specific snapshot
update_rollback snapshot_1234567890

# Force rollback without confirmation
update_rollback --force snapshot_1234567890
```

#### Snapshot Manager

```bash
# Create full system snapshot
snapshot_manager --create "Before major update"

# Create incremental snapshot
snapshot_manager --create "Daily backup" --type incremental

# List all snapshots
snapshot_manager --list --verbose

# Delete old snapshot
snapshot_manager --delete snapshot_1234567890
```

### Programming Examples

#### Basic Update Check

```c
#include "oaos/update.h"

int main() {
    // Initialize update manager
    if (oaos_update_init() != 0) {
        fprintf(stderr, "Failed to connect to Update Manager\n");
        return 1;
    }
    
    // Check for updates
    oaos_update_package_t updates[10];
    int count = oaos_update_check_updates(updates, 10, 0);
    
    if (count > 0) {
        printf("Found %d available updates:\n", count);
        for (int i = 0; i < count; i++) {
            printf("- %s: %s\n", updates[i].package_id, updates[i].description);
        }
    } else {
        printf("No updates available\n");
    }
    
    oaos_update_cleanup();
    return 0;
}
```

#### Update Installation with Rollback

```c
#include "oaos/update.h"

int main() {
    oaos_update_init();
    
    const char* package_id = "oaos-system-2024.1.1";
    const char* update_path = "/tmp/oaos-system-2024.1.1.img";
    
    // Download update
    printf("Downloading update...\n");
    if (oaos_update_download(package_id, update_path) != 0) {
        fprintf(stderr, "Download failed\n");
        return 1;
    }
    
    // Install with snapshot creation (Requirement 4.2)
    printf("Installing update with snapshot...\n");
    char snapshot_id[64];
    if (oaos_update_install(package_id, update_path, 1, snapshot_id) == 0) {
        printf("Update installed successfully\n");
        printf("Rollback snapshot: %s\n", snapshot_id);
    } else {
        fprintf(stderr, "Installation failed\n");
        return 1;
    }
    
    oaos_update_cleanup();
    return 0;
}
```

#### System Snapshot Management

```c
#include "oaos/update.h"

int main() {
    oaos_update_init();
    
    // Create system snapshot
    char snapshot_id[64];
    if (oaos_update_create_snapshot("Manual backup", 
                                   OAOS_SNAPSHOT_TYPE_FULL, 
                                   snapshot_id) == 0) {
        printf("Snapshot created: %s\n", snapshot_id);
    }
    
    // List snapshots
    oaos_system_snapshot_t snapshots[20];
    int count = oaos_update_list_snapshots(snapshots, 20);
    
    printf("Available snapshots:\n");
    for (int i = 0; i < count; i++) {
        printf("- %s: %s\n", snapshots[i].snapshot_id, 
               snapshots[i].description);
    }
    
    oaos_update_cleanup();
    return 0;
}
```

## Requirements Implementation

### Requirement 4.1: User Review and Approval
> "WHEN updates are available THEN the system SHALL allow users to review changes before installation"

**Implementation:**
- ✅ **Update metadata display** with changelog and impact information
- ✅ **User confirmation prompts** before any system modifications
- ✅ **Review interface** showing package details and requirements
- ✅ **Approval workflow** with explicit user consent
- ✅ **Maintenance window scheduling** for user-controlled timing

### Requirement 4.2: Rollback Mechanism
> "WHEN an update is installed THEN the system SHALL maintain a rollback mechanism to previous versions"

**Implementation:**
- ✅ **Automatic snapshot creation** before major updates
- ✅ **System state preservation** with full and incremental backups
- ✅ **One-click rollback** to previous working configurations
- ✅ **Boot configuration management** for seamless recovery
- ✅ **Integrity verification** of rollback snapshots

## Security Considerations

### Update Security
- **Digital signature verification** for all update packages
- **Certificate chain validation** against trusted authorities
- **Integrity checking** using cryptographic hashes
- **Secure download channels** with TLS encryption
- **Package authenticity** verification before installation

### Rollback Security
- **Snapshot integrity** verification before rollback
- **Secure boot chain** preservation during rollback
- **Permission validation** for rollback operations
- **Audit logging** of all rollback activities
- **Recovery mechanisms** for corrupted snapshots

### System Protection
- **Atomic operations** to prevent partial updates
- **Backup verification** before destructive operations
- **Safe mode support** for recovery scenarios
- **Emergency rollback** capabilities
- **System integrity monitoring** during updates

## Testing

### Unit Tests

```bash
# Run all tests
./test_update

# Run specific test categories
./test_update --category=snapshots
./test_update --category=rollback
```

### Integration Tests

```bash
# Test with mock update service
./test_update_integration

# Test rollback mechanisms
./test_rollback_integration

# Test delta update system
./test_delta_updates
```

### Performance Tests

```bash
# Benchmark update performance
./benchmark_updates

# Test snapshot creation speed
./benchmark_snapshots

# Memory usage analysis
valgrind --tool=memcheck ./test_update
```

## Troubleshooting

### Common Issues

#### Service Won't Start

```bash
# Check service status
sudo systemctl status update_manager

# Check logs
sudo journalctl -u update_manager

# Verify permissions
ls -la /var/lib/oaos/
```

#### Update Download Failures

```bash
# Check network connectivity
curl -I https://updates.oaos.org

# Verify disk space
df -h /var/cache/oaos/

# Check update server configuration
cat /etc/oaos/update/update.conf
```

#### Rollback Issues

```bash
# List available snapshots
snapshot_manager --list

# Verify snapshot integrity
update_rollback --verify snapshot_id

# Check boot configuration
ls -la /boot/
```

### Debug Mode

Enable debug logging by setting environment variable:

```bash
export OAOS_UPDATE_DEBUG=1
update_manager
```

### Log Files

- Service logs: `/var/log/oaos/update_manager.log`
- Update history: `/var/log/oaos/update_history.log`
- System logs: `journalctl -u update_manager`

## Advanced Features

### Delta Update Algorithm

The delta update system uses advanced binary diff algorithms:

1. **Block-level comparison** between old and new system images
2. **Compression optimization** using multiple algorithms (zlib, lzma, bzip2)
3. **Bandwidth reduction** of 70-80% compared to full updates
4. **Integrity verification** of delta patches before application

### A/B Partition Support

For devices with A/B partition layouts:

1. **Atomic updates** with instant rollback capability
2. **Background installation** while system remains operational
3. **Seamless switching** between partitions on reboot
4. **Automatic fallback** if new partition fails to boot

### Staged Rollout System

Enterprise-grade rollout management:

1. **Percentage-based deployment** (e.g., 1%, 10%, 50%, 100%)
2. **Success metrics monitoring** with automatic pause triggers
3. **Canary releases** for early adopters
4. **Geographic rollout** control for global deployments

## Contributing

### Development Setup

```bash
# Clone repository
git clone https://github.com/oaos/update-manager.git
cd update-manager

# Install development dependencies
sudo apt-get install cmake gcc libssl-dev zlib1g-dev liblzma-dev

# Build in debug mode
mkdir build-debug
cd build-debug
cmake -DCMAKE_BUILD_TYPE=Debug ..
make
```

### Code Style

- Follow Linux kernel coding style
- Use meaningful variable and function names
- Add comprehensive comments for complex algorithms
- Include unit tests for new functionality

### Submitting Changes

1. Create feature branch from main
2. Implement changes with tests
3. Ensure all tests pass
4. Submit pull request with detailed description

## License

This project is licensed under the GPL v2 License - see the LICENSE file for details.

## Support

- Documentation: https://docs.oaos.org/update
- Issues: https://github.com/oaos/update-manager/issues
- Discussions: https://github.com/oaos/update-manager/discussions
- Email: update@oaos.org