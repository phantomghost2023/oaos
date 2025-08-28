#!/bin/bash
set -e

# Open Android OS Kernel Build Script

KERNEL_VERSION=${1:-6.6}
BUILD_TYPE=${2:-debug}
ARCH=${3:-arm64}
CROSS_COMPILE=${4:-aarch64-none-linux-gnu-}
JOBS=${5:-$(nproc)}

KERNEL_SOURCE_DIR="linux-${KERNEL_VERSION}"
BUILD_DIR="../build/kernel-${ARCH}-${BUILD_TYPE}"

echo "Building Open Android OS Kernel"
echo "Version: ${KERNEL_VERSION}"
echo "Architecture: ${ARCH}"
echo "Build type: ${BUILD_TYPE}"
echo "Cross compiler: ${CROSS_COMPILE}"
echo "Jobs: ${JOBS}"

# Check if kernel source is prepared
if [ ! -d "$KERNEL_SOURCE_DIR" ]; then
    echo "Kernel source not found. Running prepare script..."
    ./scripts/prepare-kernel.sh $KERNEL_VERSION
fi

cd $KERNEL_SOURCE_DIR

# Create build directory
mkdir -p $BUILD_DIR

# Configure kernel
echo "Configuring kernel..."
make ARCH=$ARCH CROSS_COMPILE=$CROSS_COMPILE O=$BUILD_DIR oaos_defconfig

# Apply build-type specific configuration
case $BUILD_TYPE in
    "debug")
        echo "Enabling debug options..."
        scripts/config --file $BUILD_DIR/.config \
            --enable DEBUG_INFO \
            --enable DEBUG_KERNEL \
            --enable MAGIC_SYSRQ \
            --enable KGDB \
            --enable OAOS_DEBUG
        ;;
    "release")
        echo "Optimizing for release..."
        scripts/config --file $BUILD_DIR/.config \
            --disable DEBUG_INFO \
            --disable DEBUG_KERNEL \
            --disable MAGIC_SYSRQ \
            --disable KGDB \
            --disable OAOS_DEBUG \
            --enable CC_OPTIMIZE_FOR_SIZE
        ;;
esac

# Update configuration
make ARCH=$ARCH CROSS_COMPILE=$CROSS_COMPILE O=$BUILD_DIR olddefconfig

# Build kernel
echo "Building kernel image..."
make ARCH=$ARCH CROSS_COMPILE=$CROSS_COMPILE O=$BUILD_DIR -j$JOBS Image

# Build device tree blobs
echo "Building device tree blobs..."
make ARCH=$ARCH CROSS_COMPILE=$CROSS_COMPILE O=$BUILD_DIR -j$JOBS dtbs

# Build modules
echo "Building kernel modules..."
make ARCH=$ARCH CROSS_COMPILE=$CROSS_COMPILE O=$BUILD_DIR -j$JOBS modules

# Install modules to staging directory
echo "Installing modules..."
make ARCH=$ARCH CROSS_COMPILE=$CROSS_COMPILE O=$BUILD_DIR \
    INSTALL_MOD_PATH=$BUILD_DIR/modules modules_install

echo "Kernel build completed successfully!"
echo "Kernel image: $BUILD_DIR/arch/$ARCH/boot/Image"
echo "Modules: $BUILD_DIR/modules/"
echo "Device trees: $BUILD_DIR/arch/$ARCH/boot/dts/"