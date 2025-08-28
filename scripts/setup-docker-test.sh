#!/bin/bash

# Open Android OS Docker Test Setup
# Creates a Docker environment for testing OAOS

set -e

echo "🐳 Setting up Docker test environment for Open Android OS"
echo "========================================================="

# Create Docker test environment
cat > docker/Dockerfile.test << 'EOF'
FROM ubuntu:20.04

# Prevent interactive prompts during package installation
ENV DEBIAN_FRONTEND=noninteractive

# Install build dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    ninja-build \
    git \
    python3 \
    python3-pip \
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
    qemu-system-arm \
    qemu-system-x86 \
    gcc-aarch64-linux-gnu \
    g++-aarch64-linux-gnu \
    && rm -rf /var/lib/apt/lists/*

# Install Google Test
RUN apt-get update && apt-get install -y \
    libgtest-dev \
    libgmock-dev \
    && rm -rf /var/lib/apt/lists/*

# Set working directory
WORKDIR /workspace

# Copy project files
COPY . .

# Make scripts executable
RUN chmod +x scripts/*.sh

# Default command
CMD ["/bin/bash"]
EOF

# Create Docker Compose for easier management
cat > docker-compose.test.yml << 'EOF'
version: '3.8'

services:
  oaos-build:
    build:
      context: .
      dockerfile: docker/Dockerfile.test
    volumes:
      - .:/workspace
      - build-cache:/workspace/build
    working_dir: /workspace
    command: bash -c "
      mkdir -p build && cd build &&
      cmake .. -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON &&
      make -j\$(nproc) &&
      make test
    "

  oaos-emulator:
    build:
      context: .
      dockerfile: docker/Dockerfile.test
    volumes:
      - .:/workspace
      - build-cache:/workspace/build
    working_dir: /workspace
    ports:
      - "5555:5555"  # ADB port
      - "8080:8080"  # Web interface
    command: bash -c "
      cd build &&
      make system-image &&
      ../tools/sdk/tools/oaos-emulator --image oaos-system.img --headless
    "

volumes:
  build-cache:
EOF

# Create quick test script
cat > scripts/docker-quick-test.sh << 'EOF'
#!/bin/bash

echo "🚀 Running OAOS Quick Tests in Docker"
echo "====================================="

# Build and run tests
docker-compose -f docker-compose.test.yml up --build oaos-build

# Check results
if [ $? -eq 0 ]; then
    echo "✅ All tests passed!"
else
    echo "❌ Some tests failed. Check the output above."
    exit 1
fi
EOF

chmod +x scripts/docker-quick-test.sh

# Create emulator test script
cat > scripts/docker-emulator-test.sh << 'EOF'
#!/bin/bash

echo "🎮 Starting OAOS Emulator in Docker"
echo "==================================="

# Start emulator
docker-compose -f docker-compose.test.yml up --build oaos-emulator

echo "Emulator is running. Access it at http://localhost:8080"
EOF

chmod +x scripts/docker-emulator-test.sh

echo "✅ Docker test environment setup complete!"
echo ""
echo "To run tests:"
echo "  ./scripts/docker-quick-test.sh"
echo ""
echo "To start emulator:"
echo "  ./scripts/docker-emulator-test.sh"
echo ""
echo "To build manually:"
echo "  docker-compose -f docker-compose.test.yml run oaos-build bash"