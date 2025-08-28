# Open Android OS - Quick Start Guide

This guide will help you quickly build, run, and test Open Android OS on your system.

## 🚀 Quick Start Options

### Option 1: Docker (Recommended for Windows)
### Option 2: WSL2 (Windows Subsystem for Linux)
### Option 3: Native Linux Build
### Option 4: Testing Individual Components

---

## 🐳 Option 1: Docker Build and Test (Easiest)

### Prerequisites
- Docker Desktop for Windows
- 8GB+ RAM available for Docker
- 50GB+ free disk space

### Step 1: Build Docker Environment
```bash
# Clone and enter directory
git clone https://github.com/openandroidos/oaos.git
cd oaos

# Build Docker image with all dependencies
docker build -t oaos-build -f docker/Dockerfile.build .
```

### Step 2: Build OAOS in Container
```bash
# Run build container
docker run -it --rm -v ${PWD}:/workspace oaos-build bash

# Inside container - build the system
cd /workspace
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

### Step 3: Run Tests in Container
```bash
# Run unit tests
make test

# Run integration tests
cd ../testing/integration_tests
./run_system_integration_tests.sh

# Run security tests
cd ../security_tests
./run_security_tests.sh
```

### Step 4: Run OAOS Emulator
```bash
# Build system image
make system-image

# Run in emulator
../tools/sdk/tools/oaos-emulator --image oaos-system.img --memory 2048
```

---

## 🐧 Option 2: WSL2 Build (Windows Users)

### Prerequisites
- Windows 10/11 with WSL2 enabled
- Ubuntu 20.04+ in WSL2
- 16GB+ RAM, 100GB+ free space

### Step 1: Setup WSL2 Environment
```bash
# In WSL2 Ubuntu terminal
sudo apt update && sudo apt upgrade -y

# Install build dependencies
sudo apt install -y \
    build-essential cmake ninja-build git python3 python3-pip \
    qemu-system-arm qemu-system-x86 libssl-dev libncurses-dev \
    flex bison bc kmod cpio rsync curl wget

# Install cross-compilation toolchain
sudo apt install -y gcc-aarch64-linux-gnu g++-aarch64-linux-gnu
```

### Step 2: Clone and Build
```bash
# Clone repository
git clone https://github.com/openandroidos/oaos.git
cd oaos

# Setup build environment
./scripts/setup-build-env.sh

# Build system
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

### Step 3: Test the System
```bash
# Run comprehensive tests
make test

# Run integration tests
cd ../testing/integration_tests
chmod +x run_system_integration_tests.sh
./run_system_integration_tests.sh

# Test individual components
cd ../unit_tests
./test_privacy_manager
./test_security_manager
./test_backup_system
```

### Step 4: Run in QEMU Emulator
```bash
# Build system image
cd ../build
make system-image

# Run ARM64 version in QEMU
qemu-system-aarch64 \
    -M virt -cpu cortex-a57 -smp 4 -m 2G \
    -kernel kernel/Image \
    -initrd initramfs.cpio.gz \
    -drive file=oaos-system.img,format=raw \
    -netdev user,id=net0 \
    -device virtio-net-pci,netdev=net0 \
    -nographic
```

---

## 🔧 Option 3: Testing Individual Components

If you want to test specific parts without building the entire system:

### Test System Services
```bash
# Build and test Privacy Manager
cd system/services
mkdir build && cd build
cmake .. -DBUILD_TESTING=ON
make privacy_manager
make test

# Test Privacy Manager directly
./privacy_manager &
PM_PID=$!

# Test IPC communication
echo "Testing Privacy Manager IPC..."
# (Test commands would go here)

# Cleanup
kill $PM_PID
```

### Test Android Compatibility
```bash
# Test ART integration
cd system/compatibility
mkdir build && cd build
cmake ..
make art_integration_test
./art_integration_test

# Test microG services
cd ../../microg
mkdir build && cd build
cmake ..
make microg_test
./microg_test
```

### Test UI Framework
```bash
# Test UI components
cd system/ui_framework
mkdir build && cd build
cmake .. -DBUILD_TESTING=ON
make -j4

# Run UI tests
make test

# Run graphics tests
./tests/test_graphics
./tests/test_accessibility
./tests/test_widgets
```

---

## 🧪 Option 4: Quick Component Testing (Windows Native)

For testing individual C++ components on Windows:

### Prerequisites
- Visual Studio 2019+ with C++ tools
- CMake 3.16+
- Git for Windows

### Build Individual Components
```powershell
# Open PowerShell in project directory
cd system\ui_framework

# Create build directory
mkdir build
cd build

# Configure with Visual Studio
cmake .. -G "Visual Studio 16 2019" -A x64

# Build
cmake --build . --config Release

# Run tests
ctest -C Release
```

### Test C++ Libraries
```powershell
# Test backup system
cd ..\..\backup
mkdir build && cd build
cmake .. -G "Visual Studio 16 2019" -A x64
cmake --build . --config Release
.\Release\test_backup.exe

# Test performance components
cd ..\..\performance
mkdir build && cd build
cmake .. -G "Visual Studio 16 2019" -A x64
cmake --build . --config Release
.\Release\test_performance.exe
```

---

## 📊 Verification and Testing

### System Health Check
```bash
# After building, verify system health
./scripts/verify-build.sh

# Check all components are built
ls -la build/system/services/
ls -la build/system/launcher/
ls -la build/system/settings/
```

### Run Comprehensive Test Suite
```bash
# Full test suite (takes 10-15 minutes)
cd testing
./run_all_tests.sh

# Quick smoke tests (2-3 minutes)
./run_smoke_tests.sh

# Performance benchmarks
cd performance_tests
./run_performance_tests.sh
```

### Test Android App Compatibility
```bash
# Test APK installation and execution
cd testing/compatibility_tests

# Download test APK (calculator app)
wget https://f-droid.org/repo/com.android2.calculator3_28.apk

# Test APK installation
../build/system/package_manager/package_installer \
    --install com.android2.calculator3_28.apk \
    --test-mode

# Test APK execution
../build/system/compatibility/android_launcher \
    --package com.android2.calculator3 \
    --test-mode
```

---

## 🎮 Interactive Testing

### OAOS Emulator with GUI
```bash
# Start emulator with graphics (requires X11 forwarding in WSL)
export DISPLAY=:0
./tools/sdk/tools/oaos-emulator \
    --image build/oaos-system.img \
    --gui \
    --memory 2048 \
    --cores 4
```

### Debug Mode Testing
```bash
# Start system in debug mode
OAOS_LOG_LEVEL=DEBUG \
OAOS_DEBUG_MODE=1 \
./build/system/services/system_integration_manager

# In another terminal, connect debugger
./tools/sdk/tools/oaos-debug \
    --attach system_integration_manager \
    --port 1234
```

### Live System Monitoring
```bash
# Monitor system performance
./tools/sdk/tools/oaos-monitor \
    --real-time \
    --components all \
    --output monitor.log

# View privacy dashboard
./system/libprivacy/tools/privacy_dashboard \
    --web-interface \
    --port 8080
```

---

## 🔍 Troubleshooting

### Common Issues and Solutions

#### Build Failures
```bash
# Clean build directory
rm -rf build
mkdir build && cd build

# Verbose build to see errors
cmake .. -DCMAKE_VERBOSE_MAKEFILE=ON
make VERBOSE=1

# Check dependencies
./scripts/check-dependencies.sh
```

#### Test Failures
```bash
# Run tests with verbose output
ctest --verbose

# Run specific failing test
./testing/unit_tests/test_privacy_manager --verbose

# Check test logs
cat Testing/Temporary/LastTest.log
```

#### Emulator Issues
```bash
# Check QEMU installation
qemu-system-aarch64 --version

# Test with minimal configuration
qemu-system-aarch64 -M virt -cpu cortex-a57 -m 512M -nographic

# Enable KVM acceleration (Linux only)
qemu-system-x86_64 -enable-kvm -M pc -cpu host
```

---

## 📈 Performance Testing

### Battery Life Simulation
```bash
# Run battery optimization tests
cd testing/performance_tests
./benchmark_battery_life.sh --duration 3600 --workload typical

# Results will show estimated battery life
cat battery_test_results.json
```

### Memory Usage Analysis
```bash
# Monitor memory usage during operation
./tools/performance/memory_profiler \
    --target system_integration_manager \
    --duration 300 \
    --output memory_profile.json

# Analyze results
./tools/performance/analyze_memory.py memory_profile.json
```

### App Launch Performance
```bash
# Benchmark app launch times
cd testing/performance_tests
./benchmark_app_launch.sh \
    --apps "calculator,settings,file_manager" \
    --iterations 10

# View results
cat app_launch_results.csv
```

---

## 🎯 Quick Validation Checklist

After building and testing, verify these key features work:

- [ ] System boots successfully in emulator
- [ ] Privacy Manager starts and responds to requests
- [ ] Security Manager scans and sandboxes applications
- [ ] Android APK can be installed and launched
- [ ] System applications (Launcher, Settings) work
- [ ] File Manager can browse and encrypt files
- [ ] Backup system can create and restore backups
- [ ] Update system can check for and apply updates
- [ ] Performance optimizations are active
- [ ] All tests pass without critical failures

---

## 🚀 Next Steps

Once you have OAOS running:

1. **Explore the System**: Navigate through the launcher and settings
2. **Install Apps**: Try installing APKs from F-Droid
3. **Test Privacy Features**: Check permission controls and data access monitoring
4. **Performance Tuning**: Adjust settings for optimal performance
5. **Development**: Use the SDK to create your own applications

## 📞 Getting Help

If you encounter issues:

- Check the [Troubleshooting Guide](docs/troubleshooting.md)
- Review build logs in `build/CMakeFiles/CMakeError.log`
- Ask questions in our [Forum](https://forum.openandroidos.org)
- Report bugs on [GitHub Issues](https://github.com/openandroidos/oaos/issues)

---

**Happy testing! 🎉**

The Open Android OS is now ready to run and test. Choose the option that works best for your environment and start exploring your privacy-focused mobile operating system!