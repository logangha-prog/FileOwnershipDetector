# scripts/organize_project.ps1
Write-Host "Organizing project structure..." -ForegroundColor Cyan

# Create directories
$directories = @("include", "src", "scripts", "build", "bin")
foreach ($dir in $directories) {
    if (-not (Test-Path $dir)) {
        New-Item -ItemType Directory -Path $dir | Out-Null
        Write-Host "Created directory: $dir" -ForegroundColor Green
    }
}

# Move C++ source files to src/
$cppFiles = Get-ChildItem -Filter "*.cpp" -File
foreach ($file in $cppFiles) {
    Move-Item -Path $file.FullName -Destination "src\" -Force
    Write-Host "Moved: $($file.Name) -> src/" -ForegroundColor Yellow
}

# Move header files to include/
$headerFiles = Get-ChildItem -Filter "*.h" -File
foreach ($file in $headerFiles) {
    Move-Item -Path $file.FullName -Destination "include\" -Force
    Write-Host "Moved: $($file.Name) -> include/" -ForegroundColor Yellow
}

# Move scripts to scripts/
$scriptFiles = Get-ChildItem -Filter "*.py", "*.bat", "*.ps1" -File
foreach ($file in $scriptFiles) {
    if ($file.Name -notin @("organize_project.ps1", "CMakeLists.txt")) {
        Move-Item -Path $file.FullName -Destination "scripts\" -Force
        Write-Host "Moved: $($file.Name) -> scripts/" -ForegroundColor Yellow
    }
}

# Move CMakeLists.txt to root (if not already)
if (Test-Path "src/CMakeLists.txt") {
    Move-Item -Path "src/CMakeLists.txt" -Destination "." -Force
}

Write-Host "`nProject organization complete!" -ForegroundColor Green
Write-Host "Structure:" -ForegroundColor Cyan
Write-Host "├── include/     # Header files (.h)" -ForegroundColor Cyan
Write-Host "├── src/        # Source files (.cpp)" -ForegroundColor Cyan
Write-Host "├── scripts/    # Python, batch, PowerShell scripts" -ForegroundColor Cyan
Write-Host "├── build/      # CMake build files" -ForegroundColor Cyan
Write-Host "├── bin/        # Output executables" -ForegroundColor Cyan
Write-Host "└── CMakeLists.txt" -ForegroundColor Cyan