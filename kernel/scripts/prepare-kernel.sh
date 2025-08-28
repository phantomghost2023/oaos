#!/bin/bash
set -e

KERNEL_VERSION=${1:-6.6}
KERNEL_MAJOR=$(echo $KERNEL_VERSION | cut -d. -f1)
KERNEL_SOURCE_DIR="linux-${KERNEL_VERSION}"
PATCHES_DIR="patches"
CONFIGS_DIR="configs"

echo "Preparing Linux kernel ${KERNEL_VERSION} for Open Android OS"

# Download kernel source if not present
if [ ! -d "$KERNEL_SOURCE_DIR" ]; then
    echo "Downloading Linux kernel ${KERNEL_VERSION}..."
    wget -O linux-${KERNEL_VERSION}.tar.xz \
        https://cdn.kernel.org/pub/linux/kernel/v${KERNEL_MAJOR}.x/linux-${KERNEL_VERSION}.tar.xz
    
    echo "Extracting kernel source..."
    tar -xf linux-${KERNEL_VERSION}.tar.xz
    rm linux-${KERNEL_VERSION}.tar.xz
fi

cd $KERNEL_SOURCE_DIR

# Apply OAOS-specific patches
echo "Applying Open Android OS patches..."
for patch in ../$PATCHES_DIR/*.patch; do
    if [ -f "$patch" ]; then
        echo "Applying $(basename $patch)..."
        patch -p1 < "$patch"
    fi
done

# Copy OAOS kernel configuration
echo "Setting up kernel configuration..."
cp ../$CONFIGS_DIR/oaos_defconfig arch/arm64/configs/

echo "Kernel preparation completed"
echo "To build: make ARCH=arm64 CROSS_COMPILE=aarch64-none-linux-gnu- oaos_defconfig"
echo "          make ARCH=arm64 CROSS_COMPILE=aarch64-none-linux-gnu- -j\$(nproc)"