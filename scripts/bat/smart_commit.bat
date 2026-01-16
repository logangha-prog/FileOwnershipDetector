@echo off
REM Smart Commit Helper for Kony Projects
REM This tool helps you selectively commit only YOUR changes

echo Smart Git Commit Helper for Kony Projects
echo ========================================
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

REM Run the smart commit tool
python "%~dp0smart_commit.py" %*

echo.
echo Press any key to exit...
pause >nul