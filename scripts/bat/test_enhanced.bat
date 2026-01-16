@echo off
echo Testing Enhanced File Ownership Detector
echo ========================================
echo.
echo Testing branch detection...
echo Current directory: %CD%
echo.

echo 1. Testing current branch detection:
build/FileOwnershipDetectorPersonal.exe --help

echo.
echo 2. Example usage for your workflow:
echo    build/FileOwnershipDetectorPersonal.exe --branch gabriel/my-feature "D:\app\Practice\WSElina\Elina"
echo.
echo 3. This will:
echo    - Check if you're on branch "gabriel/my-feature" 
echo    - If yes: Analyze and show only YOUR changes
echo    - If no: Show branch mismatch warning and exit
echo    - Use your Git identity: huertaga / huertaga@globalhitss.com
echo.

pause