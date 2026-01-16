@echo off
REM Enhanced compile script with Unicode support (for Windows Terminal, PowerShell 7+)
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
cd /d "d:\Banorte\tools\src"
mkdir build 2>nul

echo.
echo ╔══════════════════════════════════╗
echo ║     Compiling C++ Project...     ║
echo ╚══════════════════════════════════╝
echo Start Time: %TIME%
echo.

cl.exe /EHsc /std:c++17 /I. main.cpp WindowsFileOwnershipDetector.cpp ProcessFileMonitor.cpp OSLevelChangeDetector.cpp FastGitStatusReader.cpp /link advapi32.lib psapi.lib user32.lib /out:build\FileOwnershipDetector.exe

if %ERRORLEVEL% EQU 0 (
    echo.
    echo ╔══════════════════════════════════╗
    echo ║   ✅ BUILD SUCCESSFUL! 🎉        ║
    echo ║   📁 Output: build\FileOwnership ║
    echo ║      Detector.exe                ║
    echo ║   ⏱️  End Time: %TIME%            ║
    echo ╚══════════════════════════════════╝
    echo 🚀 Ready for use!
    echo.
) else (
    echo.
    echo ╔══════════════════════════════════╗
    echo ║   ❌ BUILD FAILED! 💥            ║
    echo ║   Error Level: %ERRORLEVEL%                ║
    echo ╚══════════════════════════════════╝
    echo.
    echo Press any key to see error details...
    pause
)