# OAOS Software Development Kit (SDK)

The OAOS SDK provides comprehensive tools and libraries for developing applications on the Open Android OS platform. It includes project templates, build tools, debugging utilities, device emulation, code signing, and publishing tools.

## Overview

The OAOS SDK enables developers to create native applications, system services, and cross-platform apps that run on OAOS devices. It supports multiple development frameworks and provides a complete toolchain for the entire development lifecycle.

### Supported Project Types

- **Native C++**: High-performance native applications using the OAOS UI framework
- **Native Rust**: Memory-safe native applications with Rust
- **Flutter**: Cross-platform applications using Google's Flutter framework
- **React Native**: JavaScript-based mobile applications
- **Web Apps**: Progressive web applications with native integration
- **System Services**: Background services and system components

## Installation

### Prerequisites

- CMake 3.16 or later
- C++17 compatible compiler (GCC 9+ or Clang 10+)
- OpenSSL development libraries
- JSON library (jsoncpp)
- At least 4GB RAM and 10GB free disk space

### Installing the SDK

1. **Download and extract the SDK**:
   ```bash
   wget https://releases.oaos.org/sdk/oaos-sdk-1.0.0.tar.gz
   tar -xzf oaos-sdk-1.0.0.tar.gz
   cd oaos-sdk-1.0.0
   ```

2. **Build and install**:
   ```bash
   mkdir build && cd build
   cmake ..
   make -j$(nproc)
   sudo make install
   ```

3. **Set up environment**:
   ```bash
   export OAOS_SDK_PATH=/usr/local/share/oaos-sdk
   export PATH=$PATH:/usr/local/bin
   ```

4. **Verify installation**:
   ```bash
   oaos-create-project --help
   ```

## Quick Start

### Creating Your First Project

1. **Create a new native C++ project**:
   ```bash
   oaos-create-project --type native-cpp --author "Your Name" MyFirstApp ./MyFirstApp
   cd MyFirstApp
   ```

2. **Build the project**:
   ```bash
   oaos-build --config debug
   ```

3. **Create and start an emulator**:
   ```bash
   oaos-emulator create --name test-device --image oaos-1.0
   oaos-emulator start test-device
   ```

4. **Run your application**:
   ```bash
   oaos-debug --device emulator ./build/MyFirstApp
   ```

## SDK Tools

### Project Management

#### oaos-create-project
Creates new OAOS projects from templates.

```bash
# Create a native C++ project
oaos-create-project --type native-cpp --author "John Doe" MyApp ./MyApp

# Create a Flutter project
oaos-create-project --type flutter --package com.example.myapp MyFlutterApp ./MyFlutterApp

# List available templates
oaos-create-project --list-templates
```

**Options:**
- `--type <type>`: Project type (native-cpp, native-rust, flutter, react-native, web-app, system-service)
- `--package <name>`: Package name (e.g., com.example.app)
- `--author <name>`: Author name
- `--description <desc>`: Project description
- `--arch <arch>`: Target architecture (arm64, arm32, x86_64, x86)
- `--template <name>`: Use specific template

#### oaos-build
Builds OAOS projects with various configurations.

```bash
# Debug build
oaos-build --config debug

# Release build with optimization
oaos-build --config release --arch arm64

# Clean build
oaos-build --clean
```

**Options:**
- `--config <config>`: Build configuration (debug, release, profile)
- `--arch <arch>`: Target architecture
- `--clean`: Clean before building
- `--verbose`: Verbose output
- `--jobs <n>`: Number of parallel build jobs

### Development Tools

#### oaos-debug
Interactive debugger for OAOS applications.

```bash
# Debug on emulator
oaos-debug --device emulator ./my_app

# Debug with breakpoints
oaos-debug --breakpoint main.cpp:42 --memory-debug ./my_app

# Attach to running process
oaos-debug --attach 1234
```

**Features:**
- Interactive debugging with GDB-like interface
- Memory debugging and leak detection
- Performance profiling integration
- Remote debugging on devices and emulators
- Breakpoint management
- Variable inspection

#### oaos-profile
Performance profiling and analysis tool.

```bash
# Profile CPU and memory usage
oaos-profile --target ./my_app --duration 60 --output profile.json

# Profile specific metrics
oaos-profile --cpu --memory --network --target ./my_app
```

**Metrics:**
- CPU usage and call graphs
- Memory allocation and leaks
- Network activity
- Disk I/O operations
- UI rendering performance

### Device Emulation

#### oaos-emulator
Manages OAOS device emulators for testing.

```bash
# Create a new emulator
oaos-emulator create --name pixel-like --image oaos-1.0 --memory 4096 --storage 64

# Start emulator
oaos-emulator start pixel-like

# List all emulators
oaos-emulator list

# Stop emulator
oaos-emulator stop pixel-like
```

**Emulator Features:**
- Multiple device configurations
- Hardware simulation (GPU, camera, sensors)
- Network simulation
- Snapshot support
- Headless mode for CI/CD

### Code Signing and Publishing

#### oaos-sign
Signs applications for distribution.

```bash
# Sign with certificate
oaos-sign --cert ./my-cert.pem --key ./my-key.pem ./my_app.apk

# Generate signing certificate
oaos-sign --generate-cert --name "My App" --output ./signing-cert.pem
```

#### oaos-publish
Publishes applications to app stores.

```bash
# Publish to OAOS Store
oaos-publish --store oaos-store --api-key <key> --app ./my_app.apk

# Publish to F-Droid
oaos-publish --store f-droid --metadata ./metadata --app ./my_app.apk
```

### Documentation

#### oaos-docs
Generates API documentation from source code.

```bash
# Generate HTML documentation
oaos-docs --input ./src --output ./docs --format html

# Generate Markdown documentation
oaos-docs --input ./src --output ./docs --format markdown
```

## Development Frameworks

### Native C++ Development

Native C++ applications provide the highest performance and direct access to OAOS system APIs.

**Key Features:**
- Direct access to OAOS Native API
- Modern C++17 features
- OAOS UI Framework integration
- Hardware acceleration support
- System service integration

**Example:**
```cpp
#include <oaos/native_api.h>
#include <oaos/ui_framework.h>

int main() {
    oaos::native_api::initialize();
    
    auto ui_context = oaos::ui::UIContext::create();
    auto window = ui_context->createWindow("My App", 800, 600);
    
    // Application logic here
    
    return 0;
}
```

### Flutter Development

Flutter applications provide cross-platform compatibility with native performance.

**Setup:**
```bash
oaos-create-project --type flutter MyFlutterApp ./MyFlutterApp
cd MyFlutterApp
flutter pub get
oaos-build --config debug
```

### React Native Development

React Native enables JavaScript-based mobile development with native components.

**Setup:**
```bash
oaos-create-project --type react-native MyReactApp ./MyReactApp
cd MyReactApp
npm install
oaos-build --config debug
```

### System Service Development

System services run in the background and provide functionality to other applications.

**Example Service:**
```cpp
#include <oaos/system_services.h>

class MyService : public oaos::SystemService {
public:
    bool initialize() override {
        // Service initialization
        return true;
    }
    
    void processRequest(const std::string& request) override {
        // Handle service requests
    }
};
```

## Project Structure

### Standard Project Layout

```
MyProject/
├── CMakeLists.txt          # Build configuration
├── oaos-project.json       # Project metadata
├── README.md               # Project documentation
├── src/                    # Source code
│   ├── main.cpp           # Application entry point
│   ├── application.h      # Main application class
│   └── application.cpp    # Application implementation
├── assets/                 # Application assets
│   ├── icons/             # Application icons
│   ├── images/            # Image resources
│   └── strings/           # Localization strings
├── tests/                  # Unit tests
└── docs/                   # Documentation
```

### Project Configuration (oaos-project.json)

```json
{
  "name": "MyProject",
  "package_name": "com.example.myproject",
  "version": "1.0.0",
  "type": 0,
  "target_arch": 0,
  "author": "Developer Name",
  "description": "My OAOS application",
  "dependencies": [
    "oaos_native_api",
    "oaos_ui_framework"
  ],
  "metadata": {
    "min_oaos_version": "1.0.0",
    "permissions": ["INTERNET", "CAMERA"]
  }
}
```

## API Reference

### Core APIs

#### Native API
Provides access to core OAOS system functionality:
- System services integration
- Hardware abstraction layer
- Privacy and security controls
- File system access
- Network operations

#### UI Framework
Modern UI toolkit with Material Design 3 support:
- Widget system
- Layout management
- Theming and styling
- Accessibility support
- Animation framework

#### System Services
Background service development:
- Service lifecycle management
- Inter-process communication
- System integration
- Resource management

### Platform Integration

#### Privacy Controls
```cpp
#include <oaos/privacy.h>

// Request permission
bool hasPermission = oaos::privacy::requestPermission("CAMERA");

// Check privacy settings
auto privacy_level = oaos::privacy::getPrivacyLevel();
```

#### Security Features
```cpp
#include <oaos/security.h>

// Encrypt sensitive data
auto encrypted = oaos::security::encrypt(data, key);

// Verify application signature
bool verified = oaos::security::verifySignature(app_path);
```

## Testing and Debugging

### Unit Testing

The SDK includes testing frameworks for comprehensive application testing:

```cpp
#include <oaos/testing.h>

TEST(MyAppTest, BasicFunctionality) {
    MyApp app;
    EXPECT_TRUE(app.initialize());
    EXPECT_EQ(app.getValue(), 42);
}
```

### Integration Testing

Test your application with system services:

```cpp
TEST(MyAppIntegration, SystemServiceInteraction) {
    MockSystemService service;
    EXPECT_CALL(service, processRequest("test"));
    
    MyApp app;
    app.sendRequest("test");
}
```

### Performance Testing

Benchmark critical application paths:

```cpp
BENCHMARK(MyAppBenchmark, DataProcessing) {
    MyApp app;
    for (auto _ : state) {
        app.processLargeDataSet(test_data);
    }
}
```

## Deployment

### Application Packaging

Applications are packaged as APK files compatible with the OAOS package manager:

```bash
# Build release version
oaos-build --config release

# Sign the application
oaos-sign --cert ./release-cert.pem --key ./release-key.pem ./build/MyApp.apk

# Verify signature
oaos-sign --verify ./build/MyApp.apk
```

### Distribution

#### OAOS Store
The official OAOS application store:

```bash
oaos-publish --store oaos-store --api-key <your-key> --app ./MyApp.apk
```

#### F-Droid
Open-source application repository:

```bash
oaos-publish --store f-droid --metadata ./fdroid-metadata --app ./MyApp.apk
```

#### Sideloading
Direct installation on devices:

```bash
adb install ./MyApp.apk
```

## Best Practices

### Performance

1. **Use Native APIs**: For performance-critical code, use native C++ APIs
2. **Optimize UI**: Use efficient layouts and minimize redraws
3. **Memory Management**: Follow RAII principles and avoid memory leaks
4. **Background Processing**: Use system services for long-running tasks

### Security

1. **Input Validation**: Always validate user input
2. **Secure Storage**: Use OAOS encryption APIs for sensitive data
3. **Permission Model**: Request minimal necessary permissions
4. **Code Signing**: Always sign release applications

### Privacy

1. **Data Minimization**: Collect only necessary user data
2. **Consent Management**: Implement clear consent mechanisms
3. **Local Processing**: Process data locally when possible
4. **Transparency**: Clearly document data usage

## Troubleshooting

### Common Issues

1. **Build Failures**
   ```bash
   # Clean and rebuild
   oaos-build --clean
   oaos-build --config debug --verbose
   ```

2. **Emulator Issues**
   ```bash
   # Reset emulator
   oaos-emulator stop <name>
   oaos-emulator delete <name>
   oaos-emulator create --name <name> --image oaos-1.0
   ```

3. **Debugging Problems**
   ```bash
   # Check device connection
   adb devices
   
   # Restart ADB server
   adb kill-server
   adb start-server
   ```

### Getting Help

- **Documentation**: https://docs.oaos.org/sdk
- **Community Forum**: https://forum.oaos.org
- **Issue Tracker**: https://github.com/oaos/sdk/issues
- **Developer Chat**: https://chat.oaos.org/developers

## Contributing

We welcome contributions to the OAOS SDK! Please see our [Contributing Guide](CONTRIBUTING.md) for details on:

- Setting up the development environment
- Coding standards and guidelines
- Submitting pull requests
- Reporting bugs and feature requests

## License

The OAOS SDK is licensed under the GPL v3 license. See [LICENSE](LICENSE) for details.

## Changelog

### Version 1.0.0
- Initial release
- Native C++ and Rust support
- Flutter and React Native integration
- Device emulator
- Code signing and publishing tools
- Comprehensive debugging tools