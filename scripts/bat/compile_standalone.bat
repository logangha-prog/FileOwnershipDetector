@echo off
echo ===============================================
echo    Standalone File Analyzer Compilation
echo ===============================================
echo.

if not exist build mkdir build

echo 🔨 Compiling standalone analyzer (no Git dependency)...
g++ -std=c++17 -O2 -march=native -Wall -Wextra -o build/StandaloneAnalyzer.exe StandaloneFileAnalyzer.cpp -ladvapi32 -lpsapi -lshlwapi -static-libgcc -static-libstdc++

if %ERRORLEVEL% equ 0 (
    echo.
    echo ✅ Compilation successful!
    echo 📄 Executable: build/StandaloneAnalyzer.exe
    echo.
    echo 🚀 FEATURES:
    echo    - NO Git dependency 
    echo    - NO VPN requirement
    echo    - Direct file system analysis
    echo    - Shows files modified in last 7 days
    echo    - Categorizes by likely modification source
    echo.
    echo Usage:
    echo   build/StandaloneAnalyzer.exe [directory_path]
    echo.
    echo This will work even when VPN blocks Git access!
    echo.
) else (
    echo.
    echo ❌ Compilation failed!
    echo Check for errors above.
    echo.
)

pause