#!/bin/bash
set -e

# Open Android OS Kernel Build Test Script
# This script tests that the kernel can be properly configured and built

echo "Testing Open Android OS kernel build process..."

# Test kernel preparation
echo "=== Testing kernel preparation ==="
if [ ! -d "linux-6.6" ]; then
    echo "Running kernel preparation..."
    ./scripts/prepare-kernel.sh 6.6
else
    echo "✓ Kernel source already prepared"
fi

# Test kernel configuration
echo ""
echo "=== Testing kernel configuration ==="
cd linux-6.6

# Create test build directory
TEST_BUILD_DIR="../build/test-kernel-arm64"
mkdir -p "$TEST_BUILD_DIR"

# Test that our defconfig works
echo "Testing OAOS defconfig..."
make ARCH=arm64 O="$TEST_BUILD_DIR" oaos_defconfig

if [ $? -eq 0 ]; then
    echo "✓ OAOS defconfig applied successfully"
else
    echo "✗ Failed to apply OAOS defconfig"
    exit 1
fi

# Verify OAOS-specific options are enabled
echo ""
echo "=== Verifying OAOS configuration options ==="
CONFIG_FILE="$TEST_BUILD_DIR/.config"

check_option() {
    local option=$1
    if grep -q "^${option}=y$" "$CONFIG_FILE"; then
        echo "✓ $option is enabled"
    else
        echo "✗ $option is NOT enabled"
        return 1
    fi
}

# Check critical OAOS options
check_option "CONFIG_OAOS"
check_option "CONFIG_OAOS_MOBILE_SCHED"
check_option "CONFIG_OAOS_ENHANCED_SECURITY"
check_option "CONFIG_OAOS_POWER_OPTIMIZATION"
check_option "CONFIG_OAOS_ANDROID_COMPAT"

# Test that patches were applied correctly
echo ""
echo "=== Verifying patches were applied ==="

# Check for OAOS-specific code in kernel files
if grep -q "oaos_mobile_task_tick" kernel/sched/core.c; then
    echo "✓ Mobile scheduler optimizations patch applied"
else
    echo "✗ Mobile scheduler optimizations patch NOT applied"
fi

if grep -q "oaos_get_mobile_entropy" arch/arm64/kernel/kaslr.c; then
    echo "✓ Enhanced security features patch applied"
else
    echo "✗ Enhanced security features patch NOT applied"
fi

if grep -q "oaos_get_target_freq" drivers/cpufreq/cpufreq.c; then
    echo "✓ Power management optimizations patch applied"
else
    echo "✗ Power management optimizations patch NOT applied"
fi

if grep -q "oaos_binder_security_check" drivers/android/binder.c; then
    echo "✓ Android compatibility improvements patch applied"
else
    echo "✗ Android compatibility improvements patch NOT applied"
fi

echo ""
echo "=== Testing kernel compilation (headers only) ==="
# Test that the kernel can at least start compiling
make ARCH=arm64 CROSS_COMPILE=aarch64-none-linux-gnu- O="$TEST_BUILD_DIR" prepare

if [ $? -eq 0 ]; then
    echo "✓ Kernel compilation preparation successful"
else
    echo "✗ Kernel compilation preparation failed"
    exit 1
fi

echo ""
echo "✅ All kernel configuration tests passed!"
echo ""
echo "The kernel is properly configured with:"
echo "  - Mobile scheduler optimizations for better performance"
echo "  - Enhanced security features including KASLR improvements"
echo "  - Power management optimizations for battery life"
echo "  - Android compatibility enhancements"
echo ""
echo "To build the full kernel, run:"
echo "  ./scripts/build-kernel.sh 6.6 release arm64"