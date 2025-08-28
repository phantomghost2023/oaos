# Open Android OS Testing Guide

This guide provides comprehensive instructions for testing Open Android OS on different platforms and environments.

## 🎯 Quick Start (Choose Your Platform)

### Windows Users (Easiest)
```batch
# Double-click this file or run in Command Prompt
test-oaos.bat
```

### Cross-Platform (Python)
```bash
# Run the Python test runner
python test-runner.py --quick
```

### Docker (Any Platform)
```bash
# Setup Docker testing environment
./scripts/setup-docker-test.sh

# Run tests in Docker
./scripts/docker-quick-test.sh
```

### Linux/WSL2 (Full Testing)
```bash
# Run comprehensive tests
./testing/integration_tests/run_system_integration_tests.sh
```

---

## 🧪 Testing Options Explained

### 1. Quick Component Test (Recommended First Run)
**What it does:** Tests core C++ components that can build on any platform
**Time:** 5-10 minutes
**Requirements:** CMake, C++ compiler

```bash
python test-runner.py --quick
```

**Tests:**
- ✅ UI Framework compilation and basic tests
- ✅ Build system functionality
- ✅ Basic component integration

### 2. Individual Component Testing
**What it does:** Tests specific OAOS components in detail
**Time:** 2-5 minutes per component
**Requirements:** CMake, C++ compiler

```bash
# Test specific components
python test-runner.py --component ui_framework
python test-runner.py --component backup
python test-runner.py --component performance
```

**Available Components:**
- `ui_framework` - Graphics and UI system
- `backup` - Backup and restore system
- `performance` - Performance optimization
- `launcher` - System launcher
- `settings` - Settings application
- `file_manager` - File management system

### 3. Docker Testing (Isolated Environment)
**What it does:** Tests complete system in isolated Docker container
**Time:** 15-30 minutes (first run), 5-10 minutes (subsequent)
**Requirements:** Docker Desktop

```bash
python test-runner.py --docker
```

**Tests:**
- ✅ Complete system build
- ✅ All unit tests
- ✅ Integration tests
- ✅ Cross-compilation
- ✅ System services

### 4. Full Integration Testing
**What it does:** Tests complete OAOS system with all services
**Time:** 20-45 minutes
**Requirements:** Linux or WSL2

```bash
python test-runner.py --integration
```

**Tests:**
- ✅ System service orchestration
- ✅ IPC communication
- ✅ Privacy and security features
- ✅ Android compatibility
- ✅ Performance benchmarks
- ✅ End-to-end workflows

---

## 🔧 Platform-Specific Instructions

### Windows 10/11

#### Option A: Native Windows Testing (Limited)
```batch
# Run the batch file
test-oaos.bat

# Or manually with PowerShell
powershell -ExecutionPolicy Bypass -File scripts/quick-test-windows.ps1
```

**What works on Windows:**
- ✅ C++ component compilation
- ✅ UI framework tests
- ✅ Backup system tests
- ✅ Performance component tests
- ❌ Linux kernel components
- ❌ System services (require Linux)

#### Option B: WSL2 (Recommended)
```bash
# In WSL2 Ubuntu terminal
sudo apt update
sudo apt install build-essential cmake git

# Clone and test
git clone https://github.com/openandroidos/oaos.git
cd oaos
python test-runner.py
```

#### Option C: Docker Desktop
```bash
# Install Docker Desktop, then:
./scripts/setup-docker-test.sh
./scripts/docker-quick-test.sh
```

### macOS

#### Prerequisites
```bash
# Install Xcode command line tools
xcode-select --install

# Install Homebrew
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

# Install dependencies
brew install cmake git python3
```

#### Testing
```bash
# Clone and test
git clone https://github.com/openandroidos/oaos.git
cd oaos
python3 test-runner.py
```

### Linux (Ubuntu/Debian)

#### Prerequisites
```bash
sudo apt update
sudo apt install -y \
    build-essential cmake git python3 \
    qemu-system-arm qemu-system-x86 \
    gcc-aarch64-linux-gnu
```

#### Testing
```bash
# Clone and test
git clone https://github.com/openandroidos/oaos.git
cd oaos
python3 test-runner.py
```

---

## 🎮 Running the Complete System

### In Emulator (After Building)
```bash
# Build system image
cd build
make system-image

# Run in QEMU emulator
qemu-system-aarch64 \
    -M virt -cpu cortex-a57 -smp 4 -m 2G \
    -kernel kernel/Image \
    -initrd initramfs.cpio.gz \
    -drive file=oaos-system.img,format=raw \
    -netdev user,id=net0 \
    -device virtio-net-pci,netdev=net0 \
    -nographic
```

### Using OAOS Emulator
```bash
# Use the built-in emulator
./tools/sdk/tools/oaos-emulator \
    --image build/oaos-system.img \
    --memory 2048 \
    --cores 4
```

### In Docker Container
```bash
# Start emulator in Docker
docker-compose -f docker-compose.test.yml up oaos-emulator

# Access at http://localhost:8080
```

---

## 📊 Understanding Test Results

### Test Output Interpretation

#### ✅ Success Indicators
```
[SUCCESS] Component built successfully
[SUCCESS] All tests passed
✅ ui_framework    PASS
✅ backup         PASS
```

#### ❌ Failure Indicators
```
[ERROR] Build failed: missing dependency
[ERROR] Test failed: assertion error
❌ component      FAIL
```

#### ⚠️ Warning Indicators
```
[WARNING] Docker not available
[WARNING] Integration tests require WSL
⚠️ Some tests skipped
```

### Test Results File
After running tests, check `test_results.json`:

```json
{
  "platform": "windows",
  "timestamp": "2024-01-15 10:30:00",
  "results": {
    "ui_framework": {
      "build": true,
      "test": true,
      "output": "All tests passed"
    },
    "backup": {
      "build": true,
      "test": false,
      "error": "Test timeout"
    }
  }
}
```

---

## 🔍 Troubleshooting Common Issues

### Build Failures

#### Missing CMake
```bash
# Windows
winget install Kitware.CMake

# macOS
brew install cmake

# Linux
sudo apt install cmake
```

#### Missing Compiler
```bash
# Windows - Install Visual Studio Build Tools
# Download from: https://visualstudio.microsoft.com/downloads/

# macOS
xcode-select --install

# Linux
sudo apt install build-essential
```

#### Missing Dependencies
```bash
# Check what's missing
python test-runner.py --component ui_framework

# Install missing packages (Linux)
sudo apt install libssl-dev libncurses-dev

# Install missing packages (macOS)
brew install openssl ncurses
```

### Runtime Failures

#### Permission Errors (Linux/macOS)
```bash
# Make scripts executable
chmod +x scripts/*.sh
chmod +x testing/integration_tests/*.sh

# Fix ownership
sudo chown -R $USER:$USER build/
```

#### Memory Issues
```bash
# Reduce parallel jobs
make -j2  # Instead of -j$(nproc)

# Increase swap space (Linux)
sudo fallocate -l 4G /swapfile
sudo chmod 600 /swapfile
sudo mkswap /swapfile
sudo swapon /swapfile
```

#### Docker Issues
```bash
# Check Docker is running
docker version

# Restart Docker Desktop (Windows/macOS)
# Or restart Docker service (Linux)
sudo systemctl restart docker

# Clean Docker cache
docker system prune -a
```

### Test Failures

#### Timeout Issues
```bash
# Increase test timeout
export CTEST_TIMEOUT=300

# Run tests with more verbose output
ctest --verbose --timeout 300
```

#### Flaky Tests
```bash
# Run tests multiple times
for i in {1..3}; do python test-runner.py --quick; done

# Run specific failing test
cd system/ui_framework/build
ctest -R specific_test_name --verbose
```

---

## 📈 Performance Testing

### Battery Life Simulation
```bash
# Run battery optimization tests
cd testing/performance_tests
./benchmark_battery_life.sh --duration 1800  # 30 minutes

# View results
cat battery_test_results.json
```

### Memory Usage Analysis
```bash
# Profile memory usage
./tools/performance/memory_profiler \
    --target system_integration_manager \
    --duration 300

# Analyze results
python tools/performance/analyze_memory.py memory_profile.json
```

### App Launch Performance
```bash
# Benchmark app launch times
cd testing/performance_tests
./benchmark_app_launch.sh --iterations 5

# View results
cat app_launch_results.csv
```

---

## 🛡️ Security Testing

### Malware Detection Test
```bash
# Test malware scanning
cd testing/security_tests
./test_malware_detection.sh

# Test with EICAR test file
echo 'X5O!P%@AP[4\PZX54(P^)7CC)7}$EICAR-STANDARD-ANTIVIRUS-TEST-FILE!$H+H*' > eicar.txt
./test_malware_scan.sh eicar.txt
```

### Permission System Test
```bash
# Test permission enforcement
cd testing/security_tests
./test_permission_enforcement.sh

# Test privacy controls
./test_privacy_controls.sh
```

### Sandboxing Test
```bash
# Test application sandboxing
cd testing/security_tests
./test_app_sandboxing.sh

# Test with sample APK
./test_apk_sandboxing.sh sample_app.apk
```

---

## 🎯 Validation Checklist

After running tests, verify these key features:

### Core System ✅
- [ ] System builds without errors
- [ ] All unit tests pass
- [ ] Integration tests complete successfully
- [ ] No critical security vulnerabilities found

### Privacy Features ✅
- [ ] Permission system works correctly
- [ ] Data access monitoring functional
- [ ] Privacy dashboard displays data
- [ ] User consent tracking works

### Security Features ✅
- [ ] Malware scanning detects threats
- [ ] Application sandboxing isolates apps
- [ ] System integrity verification works
- [ ] Secure boot process functional

### Android Compatibility ✅
- [ ] APK installation works
- [ ] Android apps launch successfully
- [ ] microG services provide API compatibility
- [ ] Performance is acceptable

### Performance ✅
- [ ] Boot time under 30 seconds
- [ ] App launch time under 3 seconds
- [ ] Memory usage optimized
- [ ] Battery life meets targets

---

## 🚀 Next Steps After Testing

Once tests pass successfully:

1. **Build Complete System**
   ```bash
   mkdir build && cd build
   cmake .. -DCMAKE_BUILD_TYPE=Release
   make -j$(nproc)
   make system-image
   ```

2. **Run in Emulator**
   ```bash
   ./tools/sdk/tools/oaos-emulator --image build/oaos-system.img
   ```

3. **Install on Device** (Advanced)
   ```bash
   fastboot flash system build/oaos-system.img
   fastboot reboot
   ```

4. **Develop Applications**
   ```bash
   ./tools/sdk/tools/oaos-create-project MyApp
   cd MyApp
   ./build.sh
   ```

---

## 📞 Getting Help

### Documentation
- [Deployment Guide](docs/DEPLOYMENT_GUIDE.md) - Complete build and deployment
- [API Reference](docs/api-reference.md) - Developer APIs
- [Troubleshooting](docs/troubleshooting.md) - Common issues and solutions

### Community Support
- **Forum**: https://forum.openandroidos.org
- **Matrix Chat**: #openandroidos:matrix.org
- **GitHub Issues**: https://github.com/openandroidos/oaos/issues

### Professional Support
- **Email**: support@openandroidos.org
- **Enterprise**: enterprise@openandroidos.org

---

**Happy Testing! 🎉**

Open Android OS is now ready for you to test and explore. Choose the testing option that works best for your environment and start experiencing your privacy-focused mobile operating system!