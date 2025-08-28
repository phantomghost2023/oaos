@echo off
REM Open Android OS Quick Test Script for Windows
REM This batch file helps Windows users quickly test OAOS

echo.
echo ========================================
echo Open Android OS Quick Test
echo ========================================
echo.

REM Check if Python is available
python --version >nul 2>&1
if %errorlevel% neq 0 (
    echo ERROR: Python is not installed or not in PATH
    echo Please install Python 3.7+ from https://python.org
    pause
    exit /b 1
)

REM Check if Git is available
git --version >nul 2>&1
if %errorlevel% neq 0 (
    echo ERROR: Git is not installed or not in PATH
    echo Please install Git from https://git-scm.com
    pause
    exit /b 1
)

echo ✓ Python and Git are available
echo.

REM Ask user what they want to test
echo What would you like to test?
echo 1. Quick component test (recommended for first run)
echo 2. Test specific component
echo 3. Test with Docker (requires Docker Desktop)
echo 4. Full integration test (requires WSL2)
echo.
set /p choice="Enter your choice (1-4): "

if "%choice%"=="1" (
    echo Running quick component test...
    python test-runner.py --quick
) else if "%choice%"=="2" (
    echo Available components: ui_framework, backup, performance, launcher, settings
    set /p component="Enter component name: "
    python test-runner.py --component %component%
) else if "%choice%"=="3" (
    echo Testing with Docker...
    python test-runner.py --docker
) else if "%choice%"=="4" (
    echo Running full integration tests...
    python test-runner.py --integration
) else (
    echo Invalid choice. Running quick test...
    python test-runner.py --quick
)

echo.
echo ========================================
echo Test completed!
echo ========================================
echo.
echo Check test_results.json for detailed results.
echo.

if exist "test_results.json" (
    echo Opening test results...
    start test_results.json
)

pause