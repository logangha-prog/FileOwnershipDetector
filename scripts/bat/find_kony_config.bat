@echo off
REM Kony Line Ending Configuration Finder
REM Helps you configure Kony to save files with consistent line endings

echo Kony Project Line Ending Configuration Finder
echo ===============================================
echo This tool helps you configure Kony to prevent LF/CRLF issues
echo.

REM Check if Python is available
python --version >nul 2>&1
if errorlevel 1 (
    echo Error: Python is not installed or not in PATH
    echo Please install Python 3.6 or higher
    pause
    exit /b 1
)

echo What would you like to do?
echo.
echo 1. Analyze configuration only (READ-ONLY, safe)
echo 2. Analyze and apply fixes (with automatic backups)
echo 3. Exit
echo.

set /p choice="Enter your choice (1-3): "

if "%choice%"=="1" (
    echo.
    echo 🔒 Running READ-ONLY analysis - no files will be changed
    echo.
    python "%~dp0kony_config_finder.py" --read-only .
) else if "%choice%"=="2" (
    echo.
    echo ⚠️  Running with modification capability - backups will be created
    echo.
    python "%~dp0kony_config_finder.py" --apply-fixes .
) else if "%choice%"=="3" (
    exit /b 0
) else (
    echo Invalid choice. Running safe READ-ONLY analysis.
    echo.
    python "%~dp0kony_config_finder.py" --read-only .
)

echo.
echo This analysis helps you configure Kony itself to prevent line ending issues.
echo Press any key to exit...
pause >nul