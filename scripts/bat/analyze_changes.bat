@echo off
REM Personal Line Ending Filter - Safe for Shared Repositories
REM This tool analyzes changes without modifying Git configuration

echo Personal Line Ending Filter for Shared Kony Projects
echo =====================================================
echo This tool helps identify REAL changes vs line-ending changes
echo without affecting the shared repository configuration.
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

REM Run the analysis
python "%~dp0personal_line_ending_filter.py" %*

echo.
echo Press any key to exit...
pause >nul