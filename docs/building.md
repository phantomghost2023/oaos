# Building Open Android OS

This document describes how to build Open Android OS from source.

## Prerequisites

### Host System Requirements

- Linux (Ubuntu 20.04+ recommended) or Windows with WSL2
- At least 16GB RAM
- At least 100GB free disk space
- Docker (for containerized builds)

### Dependencies

For native builds on Linux:
```bash
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    ninja-build \
    git \
    wget \
    curl \
    python3 \
    python3-pip \
    flex \
    bison \
    libssl-dev \
    libelf-dev \
    bc \
    kmod \
    cpio \
    rsync
```

## Building with Docker (Recommended)

The easiest way to build OAOS is using Docker, which provides a consistent build environment:

```bash
# Clone the repository
git clone https://github.com/your-org/open-android-os.git
cd open-android-os

# Build using Docker
./scripts/docker-build.sh Debug arm64
```

## Native Build

For native builds on Linux:

```bash
# Install cross-compilation toolchain
wget -O - https://developer.arm.com/-/media/Files/downloads/gnu/11.2-2022.02/binrel/gcc-arm-11.2-2022.02-x86_64-aarch64-none-linux-gnu.tar.xz | tar -xJ -C /opt/
export PATH="/opt/gcc-arm-11.2-2022.02-x86_64-aarch64-none-linux-gnu/bin:${PATH}"

# Build
./scripts/build.sh Debug arm64
```

## Build Targets

- `Debug`: Development build with debug symbols and assertions
- `Release`: Optimized production build
- `RelWithDebInfo`: Optimized build with debug symbols

## Architecture Support

Currently supported architectures:
- `arm64`: ARM 64-bit (primary target)

Planned support:
- `arm`: ARM 32-bit
- `x86_64`: Intel/AMD 64-bit (for emulator)

## Build Output

Build artifacts are placed in `build-{arch}-{type}/`:
- `kernel/`: Kernel image and modules
- `system/`: System services and libraries
- `framework/`: Application framework
- `apps/`: System applications
- `tools/`: Development tools

## Testing

Run the test suite:
```bash
cd build-arm64-Debug
ctest --output-on-failure
```

## Troubleshooting

### Common Issues

1. **Missing dependencies**: Ensure all required packages are installed
2. **Cross-compiler not found**: Check that the toolchain is in your PATH
3. **Out of memory**: Reduce parallel jobs with `-j` flag
4. **Permission errors**: Ensure Docker daemon is running and user has permissions

### Getting Help

- Check the [FAQ](faq.md)
- Open an issue on GitHub
- Join our community chat