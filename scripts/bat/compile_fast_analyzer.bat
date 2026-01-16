@echo off
echo Fast Git Content Analyzer (C++)
echo ==============================

REM Compile the fast analyzer
g++ -std=c++17 -O3 -march=native -o build/FastAnalyzer.exe fast_analyzer_main.cpp FastContentAnalyzer.cpp

if %errorlevel% == 0 (
    echo.
    echo ✅ Compilation successful!
    echo    Executable: build/FastAnalyzer.exe
    echo.
    echo 🚀 PERFORMANCE OPTIMIZED:
    echo    - Native CPU optimization (-march=native)
    echo    - Maximum optimization (-O3)  
    echo    - Optimized algorithms for hundreds of files
    echo.
    echo Usage:
    echo   build/FastAnalyzer.exe
    echo.
    echo This will be MUCH faster than Python for analyzing large numbers of files!
    echo.
) else (
    echo.
    echo ❌ Compilation failed!
    echo Check for errors above.
)

pause