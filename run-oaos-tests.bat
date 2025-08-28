@echo off
echo ========================================
echo   OAOS System Testing - Windows
echo ========================================
echo.

echo 1. Running Quick Health Check...
python quick-check.py
echo.

echo 2. Running Project Analysis...
python simple-test.py
echo.

echo 3. Testing UI Framework Component...
python test-component.py ui_framework
echo.

echo 4. Testing Launcher Component...
python test-component.py launcher
echo.

echo ========================================
echo   OAOS Testing Complete!
echo ========================================
echo.
echo To run the dashboard: python tools/system_dashboard.py
echo To test specific components: python test-component.py [component_name]
echo.
pause