@echo off
echo File Ownership Detector with Personal Change Filter (C++)
echo =======================================================

if not exist build mkdir build

g++ -std=c++17 -O3 ^
    -DWINDOWS_VERSION ^
    main.cpp ^
    OSLevelChangeDetector.cpp ^
    WindowsFileOwnershipDetector.cpp ^
    ProcessFileMonitor.cpp ^
    FastGitStatusReader.cpp ^
    PersonalChangeFilter.cpp ^
    VPNUtils.cpp ^
    -o build/FileOwnershipDetectorPersonal.exe ^
    -lpsapi -ladvapi32 -lkernel32 -static-libgcc -static-libstdc++ 2>compile_errors.txt

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ✅ Compilation successful!
    echo    Executable: build/FileOwnershipDetectorPersonal.exe
    echo.
    echo 🎯 PERSONAL CHANGE ANALYSIS:
    echo    - Identifies YOUR changes vs others
    echo    - Uses Git author information
    echo    - Checks branch ownership patterns
    echo    - Analyzes recent commit history
    echo.
    echo Usage:
    echo   build/FileOwnershipDetectorPersonal.exe --branch your-branch-name [repo_path]
    echo.
    echo Example:
    echo   build/FileOwnershipDetectorPersonal.exe --branch gabriel/my-feature "D:\app\Practice\WSElina\Elina"
    echo.
) else (
    echo.
    echo ❌ Compilation failed!
    echo Check for errors above.
    type compile_errors.txt
    echo.
    pause
)