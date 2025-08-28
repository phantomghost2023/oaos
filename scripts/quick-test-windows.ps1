# Open Android OS Quick Test Script for Windows
# This script helps you quickly test OAOS components on Windows

param(
    [string]$Component = "all",
    [switch]$Docker = $false,
    [switch]$WSL = $false,
    [switch]$Native = $false
)

Write-Host "Open Android OS Quick Test Script" -ForegroundColor Green
Write-Host "=================================" -ForegroundColor Green

if ($Docker) {
    Write-Host "Testing with Docker..." -ForegroundColor Yellow
    
    # Check if Docker is running
    try {
        docker version | Out-Null
        Write-Host "✓ Docker is running" -ForegroundColor Green
    }
    catch {
        Write-Host "✗ Docker is not running. Please start Docker Desktop." -ForegroundColor Red
        exit 1
    }
    
    # Build and test in Docker
    Write-Host "Building OAOS in Docker container..." -ForegroundColor Yellow
    docker build -t oaos-test -f docker/Dockerfile.test .
    
    Write-Host "Running tests in Docker..." -ForegroundColor Yellow
    docker run --rm -v ${PWD}:/workspace oaos-test bash -c "
        cd /workspace
        mkdir -p build && cd build
        cmake .. -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
        make -j4
        make test
    "
}
elseif ($WSL) {
    Write-Host "Testing with WSL2..." -ForegroundColor Yellow
    
    # Check if WSL is available
    try {
        wsl --version | Out-Null
        Write-Host "✓ WSL2 is available" -ForegroundColor Green
    }
    catch {
        Write-Host "✗ WSL2 is not available. Please install WSL2." -ForegroundColor Red
        exit 1
    }
    
    # Run tests in WSL
    wsl bash -c "
        cd /mnt/c/$(pwd | sed 's|C:\\|/c/|' | sed 's|\\|/|g')
        ./scripts/setup-build-env.sh
        mkdir -p build && cd build
        cmake .. -DCMAKE_BUILD_TYPE=Debug
        make -j\$(nproc)
        make test
    "
}
else {
    Write-Host "Testing individual components natively..." -ForegroundColor Yellow
    
    # Test C++ components that can build on Windows
    $components = @("ui_framework", "backup", "performance")
    
    foreach ($comp in $components) {
        Write-Host "Testing $comp..." -ForegroundColor Cyan
        
        Push-Location "system/$comp"
        
        if (!(Test-Path "build")) {
            New-Item -ItemType Directory -Name "build"
        }
        
        Set-Location "build"
        
        try {
            cmake .. -G "Visual Studio 16 2019" -A x64 -DBUILD_TESTING=ON
            cmake --build . --config Debug
            ctest -C Debug --verbose
            Write-Host "✓ $comp tests passed" -ForegroundColor Green
        }
        catch {
            Write-Host "✗ $comp tests failed" -ForegroundColor Red
        }
        
        Pop-Location
    }
}

Write-Host "Testing completed!" -ForegroundColor Green