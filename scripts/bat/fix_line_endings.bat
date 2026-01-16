@echo off
REM Git Line Ending Helper - Safe for Shared Repositories
REM Configures only YOUR local Git settings, doesn't affect the team

echo Git Line Ending Configuration Helper
echo ===================================
echo Safe for shared repositories - configures only YOUR local settings
echo.

REM Check if Python is available
python --version >nul 2>&1
if errorlevel 1 (
    echo Error: Python is not installed or not in PATH
    echo Please install Python 3.6 or higher
    pause
    exit /b 1
)

REM Check if we're in a git repository
git status >nul 2>&1
if errorlevel 1 (
    echo Error: Not in a git repository
    echo Please run this from within your git repository
    pause  
    exit /b 1
)

echo What would you like to do?
echo.
echo 1. Check current Git line ending configuration
echo 2. Configure local line ending settings (SAFE - no commits)
echo 3. Apply advanced Git settings (SAFE - no commits)  
echo 4. Do complete local configuration (SAFE - no commits)
echo 5. Exit
echo.

set /p choice="Enter your choice (1-5): "

if "%choice%"=="1" (
    python "%~dp0git_line_ending_helper.py" --check
) else if "%choice%"=="2" (
    python "%~dp0git_line_ending_helper.py" --configure
) else if "%choice%"=="3" (
    python "%~dp0git_line_ending_helper.py" --normalize
) else if "%choice%"=="4" (
    python "%~dp0git_line_ending_helper.py" --all
) else if "%choice%"=="5" (
    exit /b 0
) else (
    echo Invalid choice. Please try again.
)

echo.
echo Press any key to exit...
pause >nul