@echo off
REM Safe Line Ending Analyzer - READ ONLY
REM Does NOT change anything - just analyzes the situation

echo Safe Line Ending Analyzer (READ-ONLY)
echo ====================================
echo This tool does NOT change anything - it only analyzes and reports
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

echo Running analysis...
echo.

REM Run the safe analyzer
python "%~dp0safe_line_ending_analyzer.py"

echo.
echo This analysis changed nothing in your repository.
echo Press any key to exit...
pause >nul