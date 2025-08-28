#!/bin/bash
set -e

# Docker-based build script for cross-platform development

echo "Building Open Android OS using Docker"

# Build the Docker image
docker build -t oaos-build -f docker/Dockerfile.build .

# Run the build inside Docker
docker run --rm -v $(pwd):/workspace oaos-build /workspace/scripts/build.sh $@

echo "Docker build completed"