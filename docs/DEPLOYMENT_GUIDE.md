# Open Android OS Deployment Guide

This guide provides comprehensive instructions for building, testing, and deploying Open Android OS from source code.

## 🎯 Overview

Open Android OS is now complete and ready for deployment. This guide covers:
- Build environment setup
- Complete system compilation
- Testing and validation
- System image creation
- Deployment options

## 🔧 Prerequisites

### Hardware Requirements
- **CPU**: x86_64 or ARM64 with 8+ cores recommended
- **RAM**: 16GB minimum, 32GB recommended
- **Storage**: 200GB free space minimum
- **Network**: High-speed internet for downloading dependencies

### Software Requirements
- **OS**: Ubuntu 20.04 LTS or newer (other Linux distributions supported)
- **Docker**: Version 20.10 or newer
- **Git**: Version 2.25 or newer
- **Python**: Version 3.8 or newer
- **CMake**: Version 3.16 or newer

## 🚀 Quick Start

### 1. Clone Repository
```bash
git clone https://github.com/openandroidos/oaos.git
cd oaos
```

### 2. Setup Build Environment
```bash
# Install dependencies and setup environment
./scripts/setup-build-env.sh

# Verify environment
./scripts/verify-build-env.sh
```

### 3. Build Complete System
```bash
# Create build directory
mkdir build && cd build

# Configure build
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build all components
make -j$(nproc)

# Create system image
make system-image
```

### 4. Test System
```bash
# Run comprehensive tests
make test

# Run integration tests
cd ../testing/integration_tests
./run_system_integration_tests.sh

# Test in emulator
../tools/sdk/tools/oaos-emulator --image ../build/oaos-system.img
```

## 🏗️ Detailed Build Process

### Phase 1: Environment Setup

#### Install System Dependencies
```bash
# Ubuntu/Debian
sudo apt update
sudo apt install -y \
    build-essential \
    cmake \
    ninja-build \
    git \
    python3 \
    python3-pip \
    docker.io \
    qemu-system-arm \
    qemu-system-x86 \
    libssl-dev \
    libncurses-dev \
    flex \
    bison \
    bc \
    kmod \
    cpio \
    rsync

# Add user to docker group
sudo usermod -aG docker $USER
newgrp docker
```

#### Setup Cross-Compilation Toolchain
```bash
# Download and setup ARM64 toolchain
./scripts/setup-toolchain.sh --arch arm64

# Download and setup x86_64 toolchain
./scripts/setup-toolchain.sh --arch x86_64
```

### Phase 2: Kernel Build

#### Configure Kernel
```bash
cd kernel

# Use OAOS default configuration
make ARCH=arm64 oaos_defconfig

# Optional: Customize configuration
make ARCH=arm64 menuconfig
```

#### Build Kernel
```bash
# Build kernel image
make ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- -j$(nproc)

# Build device tree blobs
make ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- dtbs

# Build modules
make ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- modules
```

### Phase 3: System Services Build

#### Build Core Services
```bash
cd ../system

# Build all system services
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=../cmake/arm64-toolchain.cmake
make -j$(nproc)

# Install to staging area
make install DESTDIR=../staging
```

#### Build Individual Components
```bash
# Privacy Manager
make privacy_manager

# Security Manager
make security_manager

# Update Manager
make update_manager

# System Integration Manager
make system_integration_manager

# Package Manager
make package_manager
```

### Phase 4: Application Framework Build

#### Build UI Framework
```bash
cd ui_framework
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=../../cmake/arm64-toolchain.cmake
make -j$(nproc)
```

#### Build Native API Layer
```bash
cd ../../native_api
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=../../cmake/arm64-toolchain.cmake
make -j$(nproc)
```

#### Build Compatibility Layer
```bash
cd ../../compatibility
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=../../cmake/arm64-toolchain.cmake
make -j$(nproc)
```

### Phase 5: System Applications Build

#### Build System Apps
```bash
# Launcher
cd ../../launcher
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=../../cmake/arm64-toolchain.cmake
make -j$(nproc)

# Settings
cd ../../settings
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=../../cmake/arm64-toolchain.cmake
make -j$(nproc)

# File Manager
cd ../../file_manager
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=../../cmake/arm64-toolchain.cmake
make -j$(nproc)
```

### Phase 6: System Image Creation

#### Create Root Filesystem
```bash
cd ../../../scripts

# Create base filesystem structure
./create-rootfs.sh --arch arm64 --output ../build/rootfs

# Install system components
./install-system.sh --rootfs ../build/rootfs --staging ../system/staging
```

#### Create Boot Image
```bash
# Create initramfs
./create-initramfs.sh --rootfs ../build/rootfs --output ../build/initramfs.cpio.gz

# Create boot image
./create-boot-image.sh \
    --kernel ../kernel/arch/arm64/boot/Image \
    --initramfs ../build/initramfs.cpio.gz \
    --dtb ../kernel/arch/arm64/boot/dts/qcom/sdm845-mtp.dtb \
    --output ../build/boot.img
```

#### Create System Image
```bash
# Create system partition image
./create-system-image.sh \
    --rootfs ../build/rootfs \
    --size 4G \
    --output ../build/system.img

# Create complete flashable image
./create-flashable-image.sh \
    --boot ../build/boot.img \
    --system ../build/system.img \
    --output ../build/oaos-complete.img
```

## 🧪 Testing and Validation

### Unit Testing
```bash
cd build

# Run all unit tests
make test

# Run specific component tests
make test-privacy-manager
make test-security-manager
make test-update-manager
```

### Integration Testing
```bash
cd testing/integration_tests

# Run system integration tests
./run_system_integration_tests.sh

# Run specific integration tests
./test_service_orchestration.sh
./test_ipc_communication.sh
./test_error_recovery.sh
```

### Security Testing
```bash
cd testing/security_tests

# Run security test suite
./run_security_tests.sh

# Run specific security tests
./test_sandboxing.sh
./test_malware_detection.sh
./test_permission_enforcement.sh
```

### Performance Testing
```bash
cd testing/performance_tests

# Run performance benchmarks
./run_performance_tests.sh

# Run specific performance tests
./benchmark_boot_time.sh
./benchmark_memory_usage.sh
./benchmark_battery_life.sh
```

### Emulator Testing
```bash
# Start OAOS emulator
./tools/sdk/tools/oaos-emulator \
    --image build/oaos-complete.img \
    --memory 2048 \
    --cores 4

# Run automated tests in emulator
./testing/emulator_tests/run_emulator_tests.sh
```

## 📦 Deployment Options

### Option 1: Emulator Deployment
```bash
# Quick testing deployment
./tools/sdk/tools/oaos-emulator --image build/oaos-complete.img

# Development deployment with debugging
./tools/sdk/tools/oaos-emulator \
    --image build/oaos-complete.img \
    --debug \
    --gdb-port 1234
```

### Option 2: QEMU Deployment
```bash
# ARM64 QEMU deployment
qemu-system-aarch64 \
    -M virt \
    -cpu cortex-a57 \
    -smp 4 \
    -m 2G \
    -kernel build/kernel/Image \
    -initrd build/initramfs.cpio.gz \
    -drive file=build/oaos-complete.img,format=raw \
    -netdev user,id=net0 \
    -device virtio-net-pci,netdev=net0 \
    -nographic

# x86_64 QEMU deployment
qemu-system-x86_64 \
    -M pc \
    -cpu host \
    -smp 4 \
    -m 2G \
    -kernel build/kernel/bzImage \
    -initrd build/initramfs.cpio.gz \
    -drive file=build/oaos-complete.img,format=raw \
    -netdev user,id=net0 \
    -device e1000,netdev=net0 \
    -enable-kvm
```

### Option 3: Hardware Deployment
```bash
# Flash to device (requires unlocked bootloader)
fastboot flash boot build/boot.img
fastboot flash system build/system.img
fastboot reboot

# Or flash complete image
fastboot flash all build/oaos-complete.img
fastboot reboot
```

### Option 4: Container Deployment
```bash
# Build container image
docker build -t oaos:latest .

# Run in container
docker run -it --privileged oaos:latest

# Run with hardware access
docker run -it --privileged --device /dev/kvm oaos:latest
```

## 🔧 Configuration

### Build Configuration Options
```bash
# Debug build
cmake .. -DCMAKE_BUILD_TYPE=Debug -DENABLE_DEBUG_LOGGING=ON

# Release build with optimizations
cmake .. -DCMAKE_BUILD_TYPE=Release -DENABLE_OPTIMIZATIONS=ON

# Custom architecture
cmake .. -DTARGET_ARCH=arm64 -DCMAKE_TOOLCHAIN_FILE=cmake/arm64-toolchain.cmake

# Enable specific features
cmake .. -DENABLE_MICROG=ON -DENABLE_COMPATIBILITY_LAYER=ON
```

### Runtime Configuration
```bash
# System configuration
export OAOS_LOG_LEVEL=INFO
export OAOS_CONFIG_DIR=/etc/oaos
export OAOS_DATA_DIR=/var/lib/oaos

# Privacy settings
export OAOS_PRIVACY_MODE=STRICT
export OAOS_TELEMETRY_ENABLED=false

# Performance settings
export OAOS_PERFORMANCE_MODE=BALANCED
export OAOS_BATTERY_OPTIMIZATION=true
```

## 🐛 Troubleshooting

### Common Build Issues

#### Missing Dependencies
```bash
# Install missing packages
sudo apt install -y $(cat scripts/build-dependencies.txt)

# Update package lists
sudo apt update && sudo apt upgrade
```

#### Cross-Compilation Issues
```bash
# Verify toolchain installation
./scripts/verify-toolchain.sh --arch arm64

# Reinstall toolchain if needed
./scripts/setup-toolchain.sh --arch arm64 --force
```

#### Memory Issues
```bash
# Reduce parallel jobs
make -j4  # Instead of -j$(nproc)

# Enable swap if needed
sudo fallocate -l 8G /swapfile
sudo chmod 600 /swapfile
sudo mkswap /swapfile
sudo swapon /swapfile
```

### Runtime Issues

#### Boot Failures
```bash
# Check kernel logs
dmesg | grep -i error

# Verify image integrity
./scripts/verify-image.sh build/oaos-complete.img

# Boot in recovery mode
./tools/sdk/tools/oaos-emulator --image build/oaos-complete.img --recovery
```

#### Service Failures
```bash
# Check service status
systemctl status oaos-system-integration

# View service logs
journalctl -u oaos-privacy-manager -f

# Debug service startup
OAOS_LOG_LEVEL=DEBUG /system/services/privacy_manager
```

## 📊 Performance Optimization

### Build Performance
```bash
# Use ccache for faster rebuilds
export USE_CCACHE=1
export CCACHE_DIR=$HOME/.ccache

# Use ninja build system
cmake .. -GNinja
ninja -j$(nproc)

# Parallel linking
export LDFLAGS="-Wl,--threads"
```

### Runtime Performance
```bash
# Enable performance governor
echo performance | sudo tee /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor

# Optimize memory settings
echo 1 | sudo tee /proc/sys/vm/swappiness
echo 10 | sudo tee /proc/sys/vm/vfs_cache_pressure
```

## 🔒 Security Considerations

### Build Security
```bash
# Verify source integrity
./scripts/verify-source-integrity.sh

# Enable security features
cmake .. -DENABLE_STACK_PROTECTION=ON -DENABLE_FORTIFY_SOURCE=ON

# Sign images
./scripts/sign-image.sh build/oaos-complete.img
```

### Deployment Security
```bash
# Verify image signature before deployment
./scripts/verify-signature.sh build/oaos-complete.img

# Enable secure boot
fastboot oem enable-secure-boot

# Lock bootloader after deployment (optional)
fastboot oem lock
```

## 📈 Monitoring and Maintenance

### System Monitoring
```bash
# Monitor system health
./tools/sdk/tools/oaos-monitor --health

# Check performance metrics
./tools/sdk/tools/oaos-monitor --performance

# View system logs
./tools/sdk/tools/oaos-monitor --logs
```

### Updates and Maintenance
```bash
# Check for updates
./tools/update/check-updates.sh

# Apply system updates
./tools/update/apply-updates.sh

# Create system backup before updates
./tools/backup/create-backup.sh --full
```

## 🎉 Deployment Verification

### Post-Deployment Checklist
- [ ] System boots successfully
- [ ] All core services start properly
- [ ] Privacy manager functional
- [ ] Security manager operational
- [ ] Android app compatibility working
- [ ] System applications launch correctly
- [ ] Network connectivity established
- [ ] Performance metrics within targets

### Validation Commands
```bash
# Verify system status
./scripts/verify-deployment.sh

# Run post-deployment tests
./testing/deployment_tests/run_deployment_tests.sh

# Generate deployment report
./scripts/generate-deployment-report.sh
```

## 📞 Support and Resources

### Documentation
- [Architecture Guide](architecture.md)
- [API Reference](api-reference.md)
- [Troubleshooting Guide](troubleshooting.md)
- [Performance Tuning](performance-tuning.md)

### Community Support
- **Forum**: https://forum.openandroidos.org
- **Matrix**: #openandroidos:matrix.org
- **Email**: support@openandroidos.org

### Professional Support
- **Enterprise Support**: enterprise@openandroidos.org
- **Consulting Services**: consulting@openandroidos.org
- **Training Programs**: training@openandroidos.org

---

**Open Android OS is now ready for production deployment!** 🚀

This deployment guide provides everything needed to build, test, and deploy a complete Open Android OS system. The project is feature-complete and production-ready.