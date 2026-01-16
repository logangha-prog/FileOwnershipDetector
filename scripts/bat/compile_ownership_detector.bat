@echo off
echo File Ownership Detector (C++)
echo ==============================

REM Compile the ownership detector with Windows libraries
g++ -std=c++17 -O3 -march=native -o build/FileOwnershipDetector.exe main.cpp OSLevelChangeDetector.cpp WindowsFileOwnershipDetector.cpp FastGitStatusReader.cpp ProcessFileMonitor.cpp -ladvapi32 -lpsapi -lkernel32

if %errorlevel% == 0 (
    echo.
    echo ✅ Compilation successful!
    echo    Executable: build/FileOwnershipDetector.exe
    echo.
    echo 🚀 PERFORMANCE OPTIMIZED:
    echo    - Native CPU optimization (-march=native)
    echo    - Maximum optimization (-O3)  
    echo    - Windows API integration
    echo    - Process and file ownership detection
    echo.
    echo Usage:
    echo   build/FileOwnershipDetector.exe [repo_path]
    echo.
    echo This will analyze file ownership and show WHO modified what files!
    echo.
) else (
    echo.
    echo ❌ Compilation failed!
    echo Check for errors above.
    echo.
    echo Common issues:
    echo - Missing Windows SDK
    echo - MinGW compiler not installed
    echo - Path issues with g++
)

pause