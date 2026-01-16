# scripts/build.ps1
param(
    [string]$BuildType = "Release",
    [string]$Generator = "Visual Studio 17 2022",
    [switch]$Clean,
    [switch]$Install
)

$ErrorActionPreference = "Stop"

Write-Host "File Ownership Detector with Personal Change Filter (C++)" -ForegroundColor Cyan
Write-Host "=======================================================" -ForegroundColor Cyan

# Clean previous build if requested
if ($Clean -or (Test-Path "build")) {
    if (Test-Path "build") {
        Remove-Item -Recurse -Force build
        Write-Host "Cleaned previous build" -ForegroundColor Yellow
    }
}

# Create build directory
New-Item -ItemType Directory -Path build -Force | Out-Null
Set-Location build

# Configure
Write-Host "`nConfiguring CMake..." -ForegroundColor Cyan
if ($Generator) {
    cmake -G $Generator -DCMAKE_BUILD_TYPE=$BuildType ..
} else {
    cmake -DCMAKE_BUILD_TYPE=$BuildType ..
}

if ($LASTEXITCODE -ne 0) {
    Write-Host "❌ CMake configuration failed!" -ForegroundColor Red
    exit 1
}

# Build
Write-Host "`nBuilding project..." -ForegroundColor Cyan
cmake --build . --config $BuildType

if ($LASTEXITCODE -ne 0) {
    Write-Host "❌ Build failed!" -ForegroundColor Red
    exit 1
}

Set-Location ..

# Install if requested
if ($Install) {
    Write-Host "`nInstalling..." -ForegroundColor Cyan
    Set-Location build
    cmake --install . --config $BuildType
    Set-Location ..
}

# Show success message
Write-Host "`n✅ Compilation successful!" -ForegroundColor Green
Write-Host "   Executable: build/bin/FileOwnershipDetectorPersonal.exe" -ForegroundColor Yellow

Write-Host "`n🎯 PERSONAL CHANGE ANALYSIS:" -ForegroundColor Cyan
Write-Host "   - Identifies YOUR changes vs others" -ForegroundColor Cyan
Write-Host "   - Uses Git author information" -ForegroundColor Cyan
Write-Host "   - Checks branch ownership patterns" -ForegroundColor Cyan
Write-Host "   - Analyzes recent commit history" -ForegroundColor Cyan

Write-Host "`nUsage:" -ForegroundColor Cyan
Write-Host "  build/bin/FileOwnershipDetectorPersonal.exe --branch your-branch-name [repo_path]" -ForegroundColor Yellow

Write-Host "`nExample:" -ForegroundColor Cyan
Write-Host "  build/bin/FileOwnershipDetectorPersonal.exe --branch gabriel/my-feature `"D:\app\Practice\WSElina\Elina`"" -ForegroundColor Yellow