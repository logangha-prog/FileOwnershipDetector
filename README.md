# Windows API File Ownership & Process Detection Tool

This C++ application uses Windows APIs to detect file ownership and process information to reliably distinguish between user-made changes and system/application-generated changes in Git repositories.

## Features

✅ **Real File Ownership Detection** - Uses Windows Security APIs to get actual file ownership  
✅ **Process Detection** - Identifies which processes have file handles open  
✅ **Kony/VoltMX Detection** - Specifically identifies Kony Visualizer processes  
✅ **Real-time File Monitoring** - Monitors file system changes as they happen  
✅ **Git Integration** - Analyzes Git status to focus on changed files  
✅ **Confidence Scoring** - Provides confidence levels for change source detection  

## Architecture

### Core Classes

- **`WindowsFileOwnershipDetector`** - Main class for file ownership and process detection
- **`ProcessFileMonitor`** - Real-time file system change monitoring
- **`OSLevelChangeDetector`** - High-level analysis and Git integration

### Key Technologies

- **Windows Security API** (`GetNamedSecurityInfo`, `ConvertSidToString`)
- **Process API** (`EnumProcesses`, `OpenProcess`, `GetModuleBaseName`)
- **File System Monitoring** (`ReadDirectoryChanges`)
- **Windows Handle Management** (`GetForegroundWindow`, `GetWindowThreadProcessId`)

## Building

### Prerequisites

- Windows 10/11
- Visual Studio 2019+ or MinGW-w64
- CMake 3.16+
- Git (for testing Git integration)

### Build Steps

```bash
# Clone or navigate to the project directory
cd /path/to/SourceTree

# Create build directory
mkdir build
cd build

# Configure with CMake
cmake ..

# Build the project
cmake --build . --config Release

# Run the executable
./bin/FileOwnershipDetector.exe
```

### Alternative: Direct Compilation (Recommended)

For faster development, use the provided compilation scripts:

```batch
# Standard compilation (ASCII-compatible, works everywhere)
.\compile.bat

# Enhanced compilation (Unicode/emoji support, for modern terminals)
.\compile-unicode.bat

# Output example:
================================
   Compiling C++ Project...
================================
Start Time: 12:25:14.76

[compilation output...]

================================
  *** BUILD SUCCESSFUL ***
  Output: build\FileOwnershipDetector.exe  
  End Time: 12:25:23.81
================================
Ready for use!
```

**Features:**
- **No pause on success**: Returns to prompt immediately after successful compilation
- **Pauses only on errors**: Shows error details and waits for user input only when compilation fails  
- **Timing information**: Shows compilation start and end times
- **Clear output location**: Shows exactly where the executable was created
- **ASCII compatible**: Works in all Windows terminals (no emoji dependency)

### Alternative: Visual Studio + CMake

Open the folder in Visual Studio and use the built-in CMake support.

## Usage

### Command Line Interface

The program supports various command-line parameters to control its behavior:

```bash
# Dry-run analysis from current directory (must be in git repo)
./FileOwnershipDetector.exe

# Analyze specific git repository
./FileOwnershipDetector.exe C:\path\to\your\git\repo

# Analyze and commit with user confirmation
./FileOwnershipDetector.exe --commit C:\path\to\your\git\repo

# Auto-commit without confirmation prompt
./FileOwnershipDetector.exe --auto-commit C:\path\to\your\git\repo

# Alternative syntax using --repo flag
./FileOwnershipDetector.exe --repo C:\path\to\your\git\repo --commit

# Set custom confidence threshold (0.0-1.0, default: 0.7)
./FileOwnershipDetector.exe --commit --confidence 0.8 C:\path\to\your\git\repo

# Quiet mode for scripts (minimal output)
./FileOwnershipDetector.exe --quiet --auto-commit C:\path\to\your\git\repo

# Large repository optimization (analyze up to 1000 files)
./FileOwnershipDetector.exe --limit 1000 C:\path\to\large\repo

# Ultra-fast mode for huge repositories (100 files max)
./FileOwnershipDetector.exe --limit 100 --quiet --auto-commit C:\path\to\huge\repo

# Show help
./FileOwnershipDetector.exe --help
```

#### Command Line Options

| Option | Short | Description |
|--------|-------|-------------|
| `--commit` | `-c` | Actually perform git commits for user-modified files |
| `--auto-commit` | `-ac` | Same as --commit but without confirmation prompt |
| `--confidence <value>` | | Set minimum confidence threshold (0.0-1.0, default: 0.7) |
| `--repo <path>` | | Specify git repository path to analyze |
| `--limit <number>` | | Maximum number of files to analyze (default: 500 for large repos) |
| `--quiet` | `-q` | Minimal output (no progress indicators) |
| `--help` | `-h` | Show usage information |

#### Repository Path Handling

The program can now work from any location and automatically:

- **Detect Git repositories**: Validates that the specified path contains a `.git` directory
- **Change working directory**: Automatically changes to the repository directory for analysis
- **Restore original location**: Returns to the original directory when finished
- **Error handling**: Provides clear error messages for invalid paths or non-git directories

**Two ways to specify repository path:**
1. **Positional argument**: `./FileOwnershipDetector.exe C:\my\git\repo`
2. **Named parameter**: `./FileOwnershipDetector.exe --repo C:\my\git\repo`

This means you can now run the tool from anywhere (like your tools directory) and point it to any Git repository without manually changing directories.

#### Progress Indicators & Performance

The program now provides detailed progress feedback during analysis:

```
Retrieving list of changed files from Git...
Found 15 changed file(s) to analyze:
  1. src/main.js
  2. config/app.properties
  3. forms/LoginForm.js
  ...

Starting analysis...
╔════════════════════════════════════════════════════════════╗
║ This process analyzes file ownership and process activity  ║
║ Each file may take several seconds to process completely   ║
╚════════════════════════════════════════════════════════════╝

📁 [1/15] (6.7%) Analyzing: src/main.js...
    📋 Checking file ownership... Owner: YOU
    🔍 Scanning running processes... Found 87 processes
    🔎 Checking for file access patterns... Checked 12 relevant processes ✅ Done (1247ms)

📁 [2/15] (13.3%) Analyzing: config/app.properties...
    📋 Checking file ownership... Owner: YOU
    🔍 Scanning running processes... Found 87 processes
    🔎 Checking for file access patterns... Checked 8 relevant processes ✅ Done (891ms)

🎉 Analysis completed! Processed 15 file(s).
```

**Performance Features:**
- **File count preview**: Shows exactly how many files will be processed
- **Real-time progress**: Percentage and file-by-file progress  
- **Timing information**: Shows processing time for each file
- **Process optimization**: Only scans relevant processes (development tools, etc.)
- **Quiet mode**: Use `--quiet` for minimal output in scripts

#### Git Status Performance Optimizations

For large repositories (like your 7,500 files), the program now includes several optimization strategies:

```
🚀 Using FastGitStatusReader for optimal performance...
📡 Strategy 1/3: Trying optimized command... ✅ Success! Found 1,247 files (234ms)
```

**Multiple Git Command Strategies:**
1. **Ultra-fast**: `git diff --name-only --cached && git diff --name-only` (staged + modified only)
2. **Fast with caching**: Uses `core.preloadindex=true` and `core.fscache=true` optimizations
3. **Git plumbing**: Uses low-level `git diff-index` commands (faster than porcelain)
4. **Timeout protection**: 15-second timeout prevents hanging on user input
5. **Alternative fallbacks**: File system scanning if Git commands fail

**Smart Filtering:**
- **File type filtering**: Focus on source code files (.js, .java, .py, etc.)
- **Directory skipping**: Ignores `/node_modules/`, `/build/`, `/dist/`, etc.
- **Size limits**: Configurable max files (default: 500 for large repos)
- **Relevance scoring**: Prioritizes recently modified files

#### Why It's Fast (SourceTree-Level Performance)

**Problem with basic `git status`:**
```bash
git status --porcelain  # Can take 10+ seconds on 7,500 files
                        # May hang on user input prompts
                        # Processes ALL files including irrelevant ones
```

**Our optimized approach:**
1. **Multiple strategies**: Tries fastest commands first
2. **Async execution**: Commands run with timeouts to prevent hanging
3. **Smart caching**: Uses Git's internal optimizations (`core.preloadindex`, `core.fscache`)
4. **Selective analysis**: Only analyzes source files you actually care about
5. **Early termination**: Stops when enough relevant files are found

**Result**: What took 30+ seconds now takes 2-5 seconds, similar to SourceTree's performance.

### Programmatic Usage

```cpp
#include "OSLevelChangeDetector.h"

OSLevelChangeDetector detector;
auto results = detector.analyzeAllGitChanges();
detector.displayResults(results);
```

### Analyzing Specific Files

```cpp
WindowsFileOwnershipDetector detector;
auto info = detector.analyzeFile("path/to/file.txt");

if (info.isUserOwned && !info.hasKonyProcesses) {
    std::cout << "File was modified by user" << std::endl;
}
```

### Real-time Monitoring

```cpp
ProcessFileMonitor monitor;
monitor.startFileSystemMonitor("C:/path/to/watch");
// Monitors and reports file changes in real-time
```

## Output Examples

### Dry-run Mode (Default)
```
Windows API File Ownership & Process Detection Tool
==================================================
Mode: DRY-RUN
Confidence threshold: 70%

=== OS-LEVEL CHANGE ANALYSIS ===

File: src/main.js
Owner: CURRENT_USER
Source: USER_CHANGE
Process: Code.exe
Confidence: 80%
------------------------

File: generated/build.xml
Owner: OTHER_USER: S-1-5-21-xxx
Source: KONY_CHANGE
Process: KonyVisualizer.exe
Confidence: 90%
------------------------

Found 1 user-modified file(s) meeting confidence threshold:
  - src/main.js

[DRY-RUN] To commit these files, you could run:
git add "src/main.js"
git commit -m "User-modified files detected by OS-level analysis"

Or run this program with --commit to actually perform the commit.
```

### Commit Mode with Confirmation
```
Mode: COMMIT
Confidence threshold: 70%

Found 1 user-modified file(s) meeting confidence threshold:
  - src/main.js

Do you want to commit these files? (y/N): y

Committing files...
Executing: git add "src/main.js"
Executing: git commit -m "User-modified files detected by OS-level analysis"
✅ Successfully committed 1 file(s)!
```

## Change Detection Logic

| Condition | Source | Confidence | Action |
|-----------|--------|------------|---------|
| User-owned file + User process | `USER_CHANGE` | 80% | ✅ Commit |
| Any file + Kony process | `KONY_CHANGE` | 90% | ❌ Skip |
| System-owned file | `SYSTEM_CHANGE` | 60% | ❌ Skip |
| Unknown ownership | `UNKNOWN_CHANGE` | 30% | ❌ Skip |

## API Reference

### WindowsFileOwnershipDetector

```cpp
// Get file ownership information
FileOwnershipInfo analyzeFile(const std::string& filepath);

// Get file owner SID
std::string getFileOwner(const std::string& filepath);

// Get processes using file
std::vector<DWORD> getProcessesWithFileOpen(const std::string& filepath);
```

### OSLevelChangeDetector

```cpp
// Analyze single file change
ChangeAnalysis analyzeFileChange(const std::string& filepath);

// Analyze all Git changes
std::vector<ChangeAnalysis> analyzeAllGitChanges();
```

## Security Considerations

- Requires appropriate Windows permissions to query file ownership
- Process enumeration requires elevated privileges for some system processes
- File handle enumeration is limited by process access rights

## Limitations

- Windows-only implementation
- Requires Git repository for Git integration features
- Process detection may be limited by Windows security policies
- File handle detection uses simplified module enumeration

## Contributing

1. Fork the repository
2. Create a feature branch
3. Implement changes with appropriate Windows API calls
4. Test on different Windows versions
5. Submit pull request

## Recommended Workflow

### From Your Tools Directory

You can now keep the executable in your tools directory and analyze any Git repository:

```powershell
# Install the tool in your tools directory
cd "D:\Banorte\tools\src\build"

# Analyze any Git repository from your tools location
.\FileOwnershipDetector.exe "C:\Projects\MyApp"

# Commit changes in a specific repository
.\FileOwnershipDetector.exe --commit "C:\Projects\MyApp"

# Automated workflow for multiple repositories
.\FileOwnershipDetector.exe --auto-commit --confidence 0.8 "C:\Projects\Project1"
.\FileOwnershipDetector.exe --auto-commit --confidence 0.8 "C:\Projects\Project2"
```

### Integration with Build Scripts

```batch
@echo off
REM Example batch script for automated analysis
set TOOL_PATH=D:\Banorte\tools\src\build\FileOwnershipDetector.exe
set PROJECT_PATH=C:\Projects\MyKonyApp

echo Analyzing Kony project for user changes...
"%TOOL_PATH%" --commit --confidence 0.75 "%PROJECT_PATH%"

if %ERRORLEVEL% EQU 0 (
    echo ✅ Analysis and commit successful
) else (
    echo ❌ Analysis failed or no changes to commit
)
```

## License

This project is provided as-is for educational and development purposes.

## Troubleshooting

### Common Issues

**"Access Denied" errors**: Run as administrator or check file permissions  
**Process enumeration fails**: Ensure appropriate Windows privileges  
**Git integration not working**: Verify Git is installed and repository is initialized  

### Debug Mode

Compile with debug symbols for detailed error information:

```bash
cmake --build . --config Debug
```