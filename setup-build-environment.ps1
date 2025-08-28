# OAOS Build Environment Setup for Windows
# This script sets up WSL2 and build tools for Open Android OS

Write-Host "🚀 Setting up OAOS Build Environment..." -ForegroundColor Green

# Check if WSL2 is installed
$wslStatus = wsl --status 2>$null
if ($LASTEXITCODE -ne 0) {
    Write-Host "❌ WSL2 not found. Installing WSL2..." -ForegroundColor Yellow
    
    # Enable WSL feature
    dism.exe /online /enable-feature /featurename:Microsoft-Windows-Subsystem-Linux /all /norestart
    dism.exe /online /enable-feature /featurename:VirtualMachinePlatform /all /norestart
    
    Write-Host "⚠️  Please restart your computer and run this script again." -ForegroundColor Yellow
    Write-Host "After restart, install Ubuntu from Microsoft Store and set WSL2 as default:" -ForegroundColor Yellow
    Write-Host "wsl --set-default-version 2" -ForegroundColor Cyan
    exit
}

Write-Host "✅ WSL2 detected" -ForegroundColor Green

# Check if Ubuntu is installed
$ubuntuCheck = wsl -l -v | Select-String "Ubuntu"
if (-not $ubuntuCheck) {
    Write-Host "❌ Ubuntu not found in WSL. Please install Ubuntu from Microsoft Store first." -ForegroundColor Red
    exit
}

Write-Host "✅ Ubuntu found in WSL" -ForegroundColor Green

# Setup Ubuntu environment for OAOS build
Write-Host "🔧 Setting up Ubuntu build environment..." -ForegroundColor Yellow

$setupScript = @"
#!/bin/bash
set -e

echo "🔧 Updating Ubuntu packages..."
sudo apt update && sudo apt upgrade -y

echo "📦 Installing build dependencies..."
sudo apt install -y \
    build-essential \
    cmake \
    ninja-build \
    git \
    python3 \
    python3-pip \
    qemu-system-arm \
    qemu-system-x86 \
    libssl-dev \
    libncurses-dev \
    flex \
    bison \
    bc \
    kmod \
    cpio \
    rsync \
    curl \
    wget \
    pkg-config \
    libjson-c-dev \
    libsystemd-dev \
    libdbus-1-dev

echo "🔨 Installing cross-compilation toolchain..."
sudo apt install -y \
    gcc-aarch64-linux-gnu \
    g++-aarch64-linux-gnu \
    gcc-arm-linux-gnueabihf \
    g++-arm-linux-gnueabihf

echo "🐍 Installing Python dependencies..."
pip3 install --user meson ninja

echo "✅ Build environment setup complete!"
echo "📍 Current directory: `$(pwd)`"
echo "🔧 GCC version: `$(gcc --version | head -n1)`"
echo "🔧 CMake version: `$(cmake --version | head -n1)`"
"@

# Write setup script to temp file and execute in WSL
$tempScript = [System.IO.Path]::GetTempFileName() + ".sh"
$setupScript | Out-File -FilePath $tempScript -Encoding UTF8

try {
    wsl bash $tempScript
    Write-Host "✅ Ubuntu build environment setup complete!" -ForegroundColor Green
} finally {
    Remove-Item $tempScript -ErrorAction SilentlyContinue
}

# Create build script for OAOS
Write-Host "📝 Creating OAOS build script..." -ForegroundColor Yellow

$buildScript = @"
#!/bin/bash
# OAOS Build Script for WSL2

set -e

PROJECT_ROOT=`$(pwd)
BUILD_DIR="`$PROJECT_ROOT/build"
INSTALL_DIR="`$PROJECT_ROOT/install"

echo "🚀 Building Open Android OS..."
echo "📁 Project root: `$PROJECT_ROOT"
echo "🔨 Build directory: `$BUILD_DIR"
echo "📦 Install directory: `$INSTALL_DIR"

# Create build directory
mkdir -p "`$BUILD_DIR"
cd "`$BUILD_DIR"

# Configure with CMake
echo "⚙️  Configuring build..."
cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="`$INSTALL_DIR" \
    -DBUILD_TESTING=ON \
    -DOAOS_TARGET_PLATFORM=linux

# Build the system
echo "🔨 Building system (this may take a while)..."
make -j`$(nproc) || make -j1

# Install
echo "📦 Installing system..."
make install

echo "✅ Build complete!"
echo "📍 Binaries installed to: `$INSTALL_DIR"
echo "🧪 Run tests with: make test"
"@

$buildScript | Out-File -FilePath "build-oaos.sh" -Encoding UTF8

Write-Host "✅ Build environment setup complete!" -ForegroundColor Green
Write-Host ""
Write-Host "Next steps:" -ForegroundColor Cyan
Write-Host "1. Run: wsl ./build-oaos.sh" -ForegroundColor White
Write-Host "2. Or use the deployment script to start services" -ForegroundColor White
Write-Host ""