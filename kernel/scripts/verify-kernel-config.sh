#!/bin/bash
set -e

# Open Android OS Kernel Configuration Verification Script

BUILD_DIR=${1:-../build/kernel-arm64-debug}
CONFIG_FILE="$BUILD_DIR/.config"

echo "Verifying Open Android OS kernel configuration..."

if [ ! -f "$CONFIG_FILE" ]; then
    echo "Error: Kernel configuration file not found at $CONFIG_FILE"
    echo "Please build the kernel first using build-kernel.sh"
    exit 1
fi

# Function to check if a config option is enabled
check_config() {
    local option=$1
    local required=${2:-y}
    
    if grep -q "^${option}=${required}$" "$CONFIG_FILE"; then
        echo "✓ $option is enabled"
        return 0
    else
        echo "✗ $option is NOT enabled (required: $required)"
        return 1
    fi
}

# Function to check if a config option is disabled
check_config_disabled() {
    local option=$1
    
    if grep -q "^# ${option} is not set$" "$CONFIG_FILE" || ! grep -q "^${option}=" "$CONFIG_FILE"; then
        echo "✓ $option is disabled"
        return 0
    else
        echo "✗ $option is enabled (should be disabled)"
        return 1
    fi
}

echo ""
echo "=== Core Architecture ==="
check_config "CONFIG_ARM64"
check_config "CONFIG_64BIT"
check_config "CONFIG_SMP"

echo ""
echo "=== OAOS Specific Features ==="
check_config "CONFIG_OAOS"
check_config "CONFIG_OAOS_MOBILE_SCHED"
check_config "CONFIG_OAOS_ENHANCED_KASLR"
check_config "CONFIG_OAOS_ENHANCED_SECURITY"
check_config "CONFIG_OAOS_POWER_OPTIMIZATION"
check_config "CONFIG_OAOS_ANDROID_COMPAT"

echo ""
echo "=== Security Features ==="
check_config "CONFIG_SECURITY"
check_config "CONFIG_SECURITY_SELINUX"
check_config "CONFIG_HARDENED_USERCOPY"
check_config "CONFIG_FORTIFY_SOURCE"
check_config "CONFIG_STACKPROTECTOR_STRONG"
check_config "CONFIG_STRICT_KERNEL_RWX"
check_config "CONFIG_STRICT_MODULE_RWX"
check_config "CONFIG_RANDOMIZE_BASE"
check_config "CONFIG_PAGE_TABLE_ISOLATION"

echo ""
echo "=== Performance Features ==="
check_config "CONFIG_PREEMPT_VOLUNTARY"
check_config "CONFIG_CFS_BANDWIDTH"
check_config "CONFIG_CGROUP_SCHED"
check_config "CONFIG_FAIR_GROUP_SCHED"

echo ""
echo "=== Power Management ==="
check_config "CONFIG_PM"
check_config "CONFIG_PM_SLEEP"
check_config "CONFIG_CPU_FREQ"
check_config "CONFIG_CPU_FREQ_DEFAULT_GOV_SCHEDUTIL"
check_config "CONFIG_CPUIDLE"

echo ""
echo "=== Android Compatibility ==="
check_config "CONFIG_ANDROID"
check_config "CONFIG_ANDROID_BINDER_IPC"
check_config "CONFIG_ANDROID_BINDERFS"
check_config "CONFIG_ASHMEM"

echo ""
echo "=== Memory Management ==="
check_config "CONFIG_TRANSPARENT_HUGEPAGE"
check_config "CONFIG_TRANSPARENT_HUGEPAGE_MADVISE"
check_config "CONFIG_COMPACTION"
check_config "CONFIG_KSM"
check_config "CONFIG_ZSWAP"

echo ""
echo "=== Filesystem Support ==="
check_config "CONFIG_EXT4_FS"
check_config "CONFIG_EXT4_FS_SECURITY"
check_config "CONFIG_F2FS_FS"
check_config "CONFIG_F2FS_FS_ENCRYPTION"
check_config "CONFIG_FUSE_FS"
check_config "CONFIG_OVERLAY_FS"

echo ""
echo "=== Cryptography ==="
check_config "CONFIG_CRYPTO_AES_ARM64_CE"
check_config "CONFIG_CRYPTO_SHA1_ARM64_CE"
check_config "CONFIG_CRYPTO_SHA2_ARM64_CE"

echo ""
echo "=== Debug Features (should be disabled in release) ==="
if grep -q "CONFIG_OAOS_DEBUG=y" "$CONFIG_FILE"; then
    echo "⚠ CONFIG_OAOS_DEBUG is enabled (development build)"
else
    echo "✓ CONFIG_OAOS_DEBUG is disabled (production ready)"
fi

echo ""
echo "Kernel configuration verification completed."

# Count any failures
FAILURES=$(grep -c "✗" /tmp/kernel_verify.log 2>/dev/null || echo "0")
if [ "$FAILURES" -gt 0 ]; then
    echo ""
    echo "❌ $FAILURES configuration issues found!"
    echo "Please review the kernel configuration and rebuild."
    exit 1
else
    echo ""
    echo "✅ All required kernel features are properly configured!"
fi