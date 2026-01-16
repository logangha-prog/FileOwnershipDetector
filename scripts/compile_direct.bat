@echo off
echo File Ownership Detector with Personal Change Filter (C++)
echo =======================================================

REM Create build directory
if not exist build mkdir build
if not exist bin mkdir bin

REM Compile with new directory structure
g++ -std=c++17 -O3 ^
    -DWINDOWS_VERSION ^
    -I./include ^
    src/main.cpp ^
    src/OSLevelChangeDetector.cpp ^
    src/WindowsFileOwnershipDetector.cpp ^
    src/ProcessFileMonitor.cpp ^
    src/FastGitStatusReader.cpp ^
    src/PersonalChangeFilter.cpp ^
    src/VPNUtils.cpp ^
    -o bin/FileOwnershipDetectorPersonal.exe ^
    -lpsapi -ladvapi32 -lkernel32 -static-libgcc -static-libstdc++ 2>build\compile_errors.txt

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ✅ Compilation successful!
    echo    Executable: bin\FileOwnershipDetectorPersonal.exe
    echo.
    echo 🎯 PERSONAL CHANGE ANALYSIS:
    echo    - Identifies YOUR changes vs others
    echo    - Uses Git author information
    echo    - Checks branch ownership patterns
    echo    - Analyzes recent commit history
    echo.
    echo Usage:
    echo   bin\FileOwnershipDetectorPersonal.exe --branch your-branch-name [repo_path]
    echo.
    echo Example:
    echo   bin\FileOwnershipDetectorPersonal.exe --branch gabriel/my-feature "D:\app\Practice\WSElina\Elina"
    echo.
    REM Copy to build directory for consistency
    copy bin\FileOwnershipDetectorPersonal.exe build\ 2>nul
) else (
    echo.
    echo ❌ Compilation failed!
    echo Check for errors above.
    type build\compile_errors.txt
    echo.
    pause
)