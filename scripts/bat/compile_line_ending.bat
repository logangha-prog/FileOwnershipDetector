@echo off
echo Compiling Line Ending Analyzer...
echo ================================

REM Compile the line ending analyzer
g++ -std=c++17 -O2 -o build/LineEndingAnalyzer.exe line_ending_main.cpp LineEndingAnalyzer.cpp

if %errorlevel% == 0 (
    echo.
    echo ✅ Compilation successful!
    echo    Executable: build/LineEndingAnalyzer.exe
    echo.
    echo Usage examples:
    echo   build/LineEndingAnalyzer.exe --analyze
    echo   build/LineEndingAnalyzer.exe --fix-config
    echo   build/LineEndingAnalyzer.exe --normalize
    echo.
) else (
    echo.
    echo ❌ Compilation failed!
    echo Check for errors above.
)

pause