# Open Android OS Kernel

This directory contains the kernel configuration, patches, and build scripts for the Open Android OS kernel, based on the Linux kernel with mobile-specific optimizations and security enhancements.

## Features

### Mobile Scheduler Optimizations (Requirement 5.1)
- **Aggressive CPU frequency scaling** for background tasks to improve battery life
- **Mobile-aware task grouping** and prioritization for better responsiveness
- **Optimized wake-up patterns** for mobile workloads
- **Background task detection** and power-efficient scheduling

### Enhanced Security Features (Requirement 6.1)
- **Enhanced KASLR** with mobile-specific entropy sources (ARM64 system counter, CPU ID registers)
- **Improved stack protection** for ARM64 architecture
- **Enhanced W^X enforcement** to prevent code injection attacks
- **Secure boot verification** hooks for system integrity
- **Additional exploit mitigations** for mobile threat landscape

### Power Management Optimizations
- **Battery-aware CPU frequency scaling** based on battery level
- **Enhanced suspend/resume handling** for faster wake times
- **Power-aware scheduling decisions** to consolidate tasks on fewer CPUs
- **Dynamic voltage and frequency scaling** improvements

### Android Compatibility Enhancements
- **Improved Binder IPC** performance and security with rate limiting
- **Enhanced ashmem** with better memory management and security checks
- **Additional Android-specific syscalls** for app classification
- **Compatibility layer hooks** for Android Runtime integration

## Directory Structure

```
kernel/
├── configs/
│   └── oaos_defconfig          # Main kernel configuration
├── patches/
│   ├── 0001-oaos-mobile-scheduler-optimizations.patch
│   ├── 0002-oaos-enhanced-security-features.patch
│   ├── 0003-oaos-power-management-optimizations.patch
│   └── 0004-oaos-android-compatibility-improvements.patch
├── scripts/
│   ├── prepare-kernel.sh       # Download and patch kernel source
│   ├── build-kernel.sh         # Build kernel with OAOS configuration
│   ├── verify-kernel-config.sh # Verify configuration options
│   └── test-kernel-build.sh    # Test kernel build process
├── Kconfig.oaos               # OAOS-specific kernel configuration options
└── README.md                  # This file
```

## Building the Kernel

### Prerequisites
- Cross-compilation toolchain (aarch64-none-linux-gnu-)
- Build essentials (make, gcc, etc.)
- wget for downloading kernel source

### Quick Start
```bash
cd kernel
./scripts/build-kernel.sh 6.6 release arm64
```

### Step-by-Step Build Process

1. **Prepare kernel source:**
   ```bash
   ./scripts/prepare-kernel.sh 6.6
   ```
   This downloads Linux 6.6, extracts it, and applies all OAOS patches.

2. **Build kernel:**
   ```bash
   ./scripts/build-kernel.sh 6.6 release arm64 aarch64-none-linux-gnu- 8
   ```
   Parameters:
   - `6.6`: Kernel version
   - `release`: Build type (debug/release)
   - `arm64`: Target architecture
   - `aarch64-none-linux-gnu-`: Cross-compiler prefix
   - `8`: Number of parallel jobs

3. **Verify configuration:**
   ```bash
   ./scripts/verify-kernel-config.sh ../build/kernel-arm64-release
   ```

### Build Types

- **Debug build**: Includes debugging symbols, KGDB support, and OAOS debug features
- **Release build**: Optimized for size and performance, debug features disabled

## Configuration Options

The kernel includes several OAOS-specific configuration options defined in `Kconfig.oaos`:

- `CONFIG_OAOS`: Enable Open Android OS extensions
- `CONFIG_OAOS_MOBILE_SCHED`: Mobile scheduler optimizations
- `CONFIG_OAOS_ENHANCED_KASLR`: Enhanced KASLR with mobile entropy
- `CONFIG_OAOS_ENHANCED_SECURITY`: Enhanced security features
- `CONFIG_OAOS_POWER_OPTIMIZATION`: Power management optimizations
- `CONFIG_OAOS_ANDROID_COMPAT`: Android compatibility enhancements
- `CONFIG_OAOS_DEBUG`: Debugging features (development only)

## Testing

Run the kernel build test to verify everything is working:

```bash
./scripts/test-kernel-build.sh
```

This test verifies:
- Kernel source preparation
- Configuration application
- OAOS-specific options are enabled
- Patches were applied correctly
- Kernel can be compiled

## Security Considerations

### Secure Boot Support
The kernel includes hooks for secure boot verification (Requirement 6.1):
- System component integrity verification during boot
- Cryptographic signature validation
- Secure boot chain of trust

### Enhanced KASLR
Mobile-specific entropy sources improve KASLR effectiveness:
- ARM64 system counter provides high-resolution timing entropy
- CPU identification registers add hardware-specific entropy
- Memory layout information contributes to randomization

### Stack Protection
Enhanced stack protection features:
- Stack canaries with random values
- Enhanced ASLR for process memory layout
- W^X enforcement to prevent code injection

## Performance Optimizations

### Mobile Scheduler (Requirement 5.1)
The mobile scheduler optimizations ensure smooth performance:
- Background tasks are deprioritized and run at lower frequencies
- Interactive tasks get priority on faster CPU cores
- Load balancing considers task types and battery level

### Power Management
Aggressive power optimizations for mobile devices:
- CPU frequency scaling based on battery level
- Task consolidation on fewer CPUs when possible
- Enhanced suspend/resume for faster wake times

## Android Compatibility

### Binder IPC Enhancements
- Security checks for system service calls
- Rate limiting to prevent abuse
- Performance optimizations for mobile workloads

### Ashmem Improvements
- Size limits to prevent excessive memory allocation
- Per-process limits for security
- Enhanced memory management

## Troubleshooting

### Build Issues
1. Ensure cross-compilation toolchain is installed and in PATH
2. Check that all required build dependencies are installed
3. Verify kernel source was properly downloaded and patched

### Configuration Issues
1. Run `verify-kernel-config.sh` to check configuration
2. Ensure OAOS-specific options are enabled in defconfig
3. Check that patches were applied correctly

### Runtime Issues
1. Enable `CONFIG_OAOS_DEBUG` for additional logging
2. Check kernel logs for OAOS-specific messages
3. Verify hardware platform compatibility

## Contributing

When modifying kernel patches or configuration:
1. Test changes with `test-kernel-build.sh`
2. Update this documentation if adding new features
3. Ensure security features remain enabled
4. Test on target hardware platforms

## License

The kernel patches and configuration are licensed under GPL v2, consistent with the Linux kernel license.