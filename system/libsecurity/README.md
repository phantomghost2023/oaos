# Open Android OS Security Manager

The Security Manager is a core system service that provides comprehensive security features for the Open Android OS, including malware scanning, application sandboxing, system integrity verification, and security event monitoring.

## Features

### Malware Scanning (Requirement 6.2)
- **Signature-based detection** using updateable malware signature database
- **Real-time scanning** of applications during installation
- **Hash-based verification** using SHA-256 checksums
- **Threat level classification** (None, Low, Medium, High, Critical)
- **Heuristic analysis** capabilities for unknown threats

### Application Sandboxing
- **SELinux-based sandboxing** with custom security policies
- **Resource limits** for memory and CPU usage
- **Filesystem access control** with allowed/denied path lists
- **Network access restrictions** based on application type
- **IPC (Inter-Process Communication) controls**

### System Integrity Verification (Requirement 6.1)
- **Boot-time integrity checks** for critical system components
- **Runtime verification** of system files and configurations
- **Secure boot support** with cryptographic verification
- **Rootkit detection** and system modification monitoring

### VPN and Secure DNS (Requirement 6.3)
- **VPN integration** with support for OpenVPN and WireGuard
- **DNS-over-HTTPS** configuration for secure DNS resolution
- **Kill switch functionality** to block traffic if VPN disconnects
- **Automatic connection** and reconnection capabilities

### Security Event Monitoring (Requirement 6.4)
- **Real-time event logging** with severity levels
- **User alerts** for critical security events
- **Event history** with configurable retention
- **Integration** with system notification system

## Architecture

### Service Components

```
Security Manager Service
├── Malware Scanner Engine
│   ├── Signature Database
│   ├── Hash Calculator
│   └── Threat Classifier
├── Sandbox Manager
│   ├── SELinux Policy Engine
│   ├── Resource Monitor
│   └── Access Controller
├── Integrity Verifier
│   ├── File Checker
│   ├── Boot Verifier
│   └── System Monitor
├── Network Security
│   ├── VPN Controller
│   ├── DNS Manager
│   └── Traffic Monitor
└── Event Logger
    ├── Event Storage
    ├── Alert System
    └── Notification Interface
```

### Client Library

The `libsecurity` library provides a C API for applications to interact with the Security Manager service:

- **Connection management** with automatic reconnection
- **Asynchronous operations** for non-blocking scans
- **Thread-safe** operations for multi-threaded applications
- **Error handling** with detailed error codes and messages

## API Reference

### Core Functions

```c
// Initialize security manager connection
int oaos_security_init(void);

// Scan application for malware
int oaos_security_scan_app(const char* app_path, oaos_scan_result_t* result);

// Create application sandbox
int oaos_security_create_sandbox(const char* app_id, 
                                const oaos_sandbox_profile_t* profile);

// Verify system integrity
int oaos_security_verify_integrity(void);

// Setup VPN connection
int oaos_security_setup_vpn(const oaos_vpn_config_t* config);

// Get security events
int oaos_security_get_events(oaos_security_event_t* events, 
                            uint32_t max_events,
                            oaos_security_level_t min_severity);
```

### Data Structures

```c
// Scan result
typedef struct {
    oaos_scan_status_t status;
    oaos_threat_level_t threat_level;
    char app_path[512];
    char threat_name[128];
    char file_hash[65];
    time_t scan_time;
    uint32_t scan_duration_ms;
} oaos_scan_result_t;

// Sandbox profile
typedef struct {
    uint32_t network_access;
    uint32_t filesystem_access;
    uint32_t device_access;
    uint32_t ipc_access;
    char allowed_paths[10][256];
    char denied_paths[10][256];
    uint32_t memory_limit_mb;
    uint32_t cpu_limit_percent;
} oaos_sandbox_profile_t;

// Security event
typedef struct {
    time_t timestamp;
    oaos_security_event_type_t type;
    char source[256];
    char description[512];
    oaos_security_level_t severity;
} oaos_security_event_t;
```

## Building

### Prerequisites

- CMake 3.16 or later
- GCC or Clang compiler
- OpenSSL development libraries
- SELinux development libraries (optional)
- pthread library

### Build Commands

```bash
# Build the security library and service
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

# Disable SELinux support
cmake -DWITH_SELINUX=OFF ..
```

## Installation

### System Service

The Security Manager runs as a system service and should be started during boot:

```bash
# Install service file
sudo cp security_manager.service /etc/systemd/system/
sudo systemctl daemon-reload

# Enable and start service
sudo systemctl enable security_manager
sudo systemctl start security_manager

# Check status
sudo systemctl status security_manager
```

### Configuration

Configuration files are located in `/etc/oaos/security/`:

- `security.conf` - Main configuration file
- `malware_signatures.db` - Malware signature database
- `selinux/` - SELinux policy files

### Permissions

The Security Manager requires root privileges to:
- Access system files for integrity verification
- Manage SELinux policies and contexts
- Monitor system processes and network connections
- Configure system-wide security settings

## Usage

### Command Line Tools

#### Security Scanner

```bash
# Scan an application
security_scan /data/app/com.example.app.apk

# Verbose output
security_scan --verbose /system/app/Calculator.apk

# JSON output
security_scan --json /tmp/suspicious_app.apk
```

#### Security Status

```bash
# Show security manager status
security_status --status

# Show recent security events
security_status --events

# Show both status and events
security_status --all

# JSON output with event filtering
security_status --all --json --level warning
```

### Programming Examples

#### Basic Application Scanning

```c
#include "oaos/security.h"

int main() {
    // Initialize security manager
    if (oaos_security_init() != 0) {
        fprintf(stderr, "Failed to connect to Security Manager\n");
        return 1;
    }
    
    // Scan application
    oaos_scan_result_t result;
    if (oaos_security_scan_app("/data/app/test.apk", &result) == 0) {
        if (result.status == OAOS_SCAN_MALWARE_DETECTED) {
            printf("MALWARE DETECTED: %s\n", result.threat_name);
        } else {
            printf("Application is clean\n");
        }
    }
    
    // Cleanup
    oaos_security_cleanup();
    return 0;
}
```

#### Creating Application Sandbox

```c
#include "oaos/security.h"

int main() {
    oaos_security_init();
    
    // Get default profile for user applications
    oaos_sandbox_profile_t profile;
    oaos_security_get_default_profile("user", &profile);
    
    // Customize profile
    profile.memory_limit_mb = 128;
    profile.cpu_limit_percent = 20;
    strcpy(profile.allowed_paths[0], "/data/app/com.example.test");
    strcpy(profile.denied_paths[0], "/system");
    
    // Create sandbox
    if (oaos_security_create_sandbox("com.example.test", &profile) == 0) {
        printf("Sandbox created successfully\n");
    }
    
    oaos_security_cleanup();
    return 0;
}
```

## Security Considerations

### Threat Model

The Security Manager protects against:
- **Malware installation** through signature-based detection
- **Privilege escalation** through application sandboxing
- **System tampering** through integrity verification
- **Network attacks** through VPN and secure DNS
- **Data exfiltration** through access controls

### Limitations

- **Zero-day threats** may not be detected by signature-based scanning
- **Advanced persistent threats** may bypass integrity checks
- **Social engineering** attacks cannot be prevented by technical measures
- **Hardware-level attacks** are outside the scope of software protection

### Best Practices

1. **Keep signatures updated** regularly from trusted sources
2. **Monitor security events** and investigate anomalies
3. **Use least privilege** principles for application permissions
4. **Enable all security features** including VPN and secure DNS
5. **Regular integrity checks** to detect system modifications

## Testing

### Unit Tests

```bash
# Run all tests
./test_security

# Run specific test categories
./test_security --category=scanning
./test_security --category=sandboxing
```

### Integration Tests

```bash
# Test with mock security service
./test_security_integration

# Test with real security service
sudo ./test_security_integration --real-service
```

### Performance Tests

```bash
# Benchmark scanning performance
./benchmark_security_scan

# Test memory usage
valgrind --tool=memcheck ./test_security
```

## Troubleshooting

### Common Issues

#### Service Won't Start

```bash
# Check service status
sudo systemctl status security_manager

# Check logs
sudo journalctl -u security_manager

# Verify permissions
ls -la /var/run/oaos/
```

#### Connection Failures

```bash
# Check socket permissions
ls -la /var/run/oaos/security_manager.sock

# Test socket connectivity
nc -U /var/run/oaos/security_manager.sock
```

#### Scanning Errors

```bash
# Check malware database
ls -la /var/lib/oaos/security/malware_signatures.db

# Verify file permissions
ls -la /path/to/app.apk

# Check available disk space
df -h /tmp
```

### Debug Mode

Enable debug logging by setting environment variable:

```bash
export OAOS_SECURITY_DEBUG=1
security_manager
```

### Log Files

- Service logs: `/var/log/oaos/security_manager.log`
- Security events: `/var/log/oaos/security_events.log`
- System logs: `journalctl -u security_manager`

## Contributing

### Development Setup

```bash
# Clone repository
git clone https://github.com/oaos/security-manager.git
cd security-manager

# Install development dependencies
sudo apt-get install cmake gcc libssl-dev libselinux1-dev

# Build in debug mode
mkdir build-debug
cd build-debug
cmake -DCMAKE_BUILD_TYPE=Debug ..
make
```

### Code Style

- Follow Linux kernel coding style
- Use meaningful variable and function names
- Add comprehensive comments for complex logic
- Include unit tests for new functionality

### Submitting Changes

1. Create feature branch from main
2. Implement changes with tests
3. Ensure all tests pass
4. Submit pull request with detailed description

## License

This project is licensed under the GPL v2 License - see the LICENSE file for details.

## Support

- Documentation: https://docs.oaos.org/security
- Issues: https://github.com/oaos/security-manager/issues
- Discussions: https://github.com/oaos/security-manager/discussions
- Email: security@oaos.org