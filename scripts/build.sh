#!/bin/bash
set -e

# Open Android OS build script

BUILD_TYPE=${1:-Debug}
TARGET_ARCH=${2:-arm64}
JOBS=${3:-$(nproc)}

echo "Building Open Android OS"
echo "Build type: $BUILD_TYPE"
echo "Target architecture: $TARGET_ARCH"
echo "Jobs: $JOBS"

# Create build directory
BUILD_DIR="build-$TARGET_ARCH-$BUILD_TYPE"
mkdir -p $BUILD_DIR
cd $BUILD_DIR

# Configure build
cmake .. \
    -DCMAKE_BUILD_TYPE=$BUILD_TYPE \
    -DCMAKE_TOOLCHAIN_FILE=../cmake/toolchain-$TARGET_ARCH.cmake \
    -GNinja

# Build
ninja -j$JOBS

echo "Build completed successfully"