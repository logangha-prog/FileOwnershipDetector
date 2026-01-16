#include "VPNUtils.h"
#include "FastGitStatusReader.h"
#include <iostream>
#include <thread>
#include <future>
#include <fstream>
#include <algorithm>
#include <functional>
#include <windows.h>
#include <sys/stat.h>
#include <cstdio>

std::vector<std::string> FastGitStatusReader::getChangedFiles(const GitStatusOptions& options) {
    std::cout << "🚀 Using FastGitStatusReader for optimal performance...\n";
    
    auto start = std::chrono::high_resolution_clock::now();
    
    // Try multiple strategies in order of preference
    std::vector<std::function<std::vector<std::string>()>> strategies = {
        [&options]() { return tryOptimizedGitCommand(options); },
        [&options]() { return tryFileSystemApproach(options); },
        [&options]() { return tryDirectIndexParsing(options); }
    };
    
    std::vector<std::string> files;
    
    for (size_t i = 0; i < strategies.size(); i++) {
        std::cout << "📡 Strategy " << (i + 1) << "/3: ";
        
        try {
            files = strategies[i]();
            if (!files.empty()) {
                auto end = std::chrono::high_resolution_clock::now();
                auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
                std::cout << "✅ Success! Found " << files.size() << " files (" << duration.count() << "ms)\n";
                break;
            } else {
                std::cout << "❌ No files found\n";
            }
        } catch (const std::exception& e) {
            std::cout << "❌ Failed: " << e.what() << "\n";
        }
    }
    
    return files;
}

std::vector<std::string> FastGitStatusReader::tryOptimizedGitCommand(const GitStatusOptions& options) {
    std::vector<std::string> files;
    
    // Debug: Show current working directory
    char cwd[1024];
    if (GetCurrentDirectoryA(sizeof(cwd), cwd)) {
        std::cout << "Current working directory: " << cwd << " ";
    }
    
    // Build repository prefix for Git commands
    std::string repoPrefix = "";
    if (!options.repositoryPath.empty()) {
        repoPrefix = "git -C \"" + options.repositoryPath + "\" ";
    } else {
        repoPrefix = "git ";
    }
    
    // Use the fastest git commands with explicit optimizations
    std::vector<std::string> commands = {
        // Ultra-fast: Only check staged/modified, skip untracked
        repoPrefix + "status --porcelain=v1 --untracked-files=no",
        // Fast: Use core.preloadindex and core.fscache optimizations
        repoPrefix + "-c core.preloadindex=true -c core.fscache=true status --porcelain=v1 --untracked-files=no",
        // Medium: Include untracked but with limits
        repoPrefix + "status --porcelain=v1 --untracked-files=normal"
    };
    
    for (const auto& baseCommand : commands) {
        std::cout << "Trying optimized command..." << std::flush;
        
        std::vector<std::string> output;
        bool gitSuccess = executeCommandWithTimeout(baseCommand, output, options.timeout);
        
        if (gitSuccess && !output.empty()) {
            std::cout << "Git returned " << output.size() << " lines ";
            
            // Parse output
            for (const auto& line : output) {
                if (line.empty()) continue;
                
                std::string filename;
                if (line.length() > 3) {
                    filename = line.substr(3); // Skip git status flags
                } else {
                    filename = line; // git diff output
                }
                
                if (!filename.empty()) {
                    files.push_back(filename);
                    
                    // Apply file limit
                    if (files.size() >= static_cast<size_t>(options.maxFiles)) {
                        std::cout << " [Limited to " << options.maxFiles << " files]";
                        return files;
                    }
                }
            }
            
            if (!files.empty()) {
                return files;
            }
        } else if (!gitSuccess) {
            // Git command failed - check for common issues
            std::cout << "Git command failed. Possible causes:\n";
            std::cout << "   • VPN disconnected (can't reach Git server)\n";
            std::cout << "   • Network connectivity issues\n";
            std::cout << "   • Git repository corruption\n";
            std::cout << "   • Permission issues\n";
            std::cout << "💡 Try: Connect VPN or check network connection\n";
        } else {
            std::cout << "Git returned no output ";
        }
    }
    
    return files;
}

std::vector<std::string> FastGitStatusReader::tryDirectIndexParsing(const GitStatusOptions& options) {
    std::vector<std::string> files;
    std::cout << "Attempting direct .git parsing (experimental)..." << std::flush;
    
    // This is a simplified approach - in a full implementation, you'd parse the .git/index file
    // For now, we'll use git plumbing commands which are faster than porcelain
    
    // Build repository prefix for Git commands
    std::string repoPrefix = "";
    if (!options.repositoryPath.empty()) {
        repoPrefix = "git -C \"" + options.repositoryPath + "\" ";
    } else {
        repoPrefix = "git ";
    }
    
    std::vector<std::string> plumbingCommands = {
        repoPrefix + "diff-index --name-only HEAD",           // Modified files
        repoPrefix + "ls-files --others --exclude-standard"   // Untracked files
    };
    
    for (const auto& command : plumbingCommands) {
        std::vector<std::string> output;
        if (executeCommandWithTimeout(command, output, std::chrono::milliseconds(2000))) {
            for (const auto& line : output) {
                if (!line.empty()) {
                    files.push_back(line);
                    if (files.size() >= static_cast<size_t>(options.maxFiles)) {
                        return files;
                    }
                }
            }
        }
    }
    
    return files;
}

std::vector<std::string> FastGitStatusReader::tryFileSystemApproach(const GitStatusOptions& options) {
    std::vector<std::string> files;
    std::cout << "Using file system monitoring approach..." << std::flush;
    
    // This simulates what SourceTree does - it often keeps a cached status
    // and uses file system watchers to detect changes
    
    try {
        // Simplified approach without filesystem library
        std::cout << "Filesystem approach not available (using fallback)";
        
        // This would normally scan for recently modified files
        // For now, return empty to avoid compilation issues
        
    } catch (const std::exception& e) {
        std::cout << "Filesystem scan failed: " << e.what();
        return {};
    }
    
    return files;
}

bool FastGitStatusReader::executeCommandWithTimeout(const std::string& command, 
                                                   std::vector<std::string>& output, 
                                                   std::chrono::milliseconds timeout) {
    
    // Create temp file in Windows temp directory, NOT in repository
    char tempPath[MAX_PATH];
    GetTempPathA(MAX_PATH, tempPath);
    
    // Create unique filename with process ID and timestamp
    std::string tempFile = std::string(tempPath) + "git_output_" + 
                          std::to_string(GetCurrentProcessId()) + "_" +
                          std::to_string(GetTickCount()) + ".tmp";
    
    auto future = std::async(std::launch::async, [&command, &output, tempFile]() {
        // Use proper quoting for the temp file path
        std::string fullCommand = command + " > \"" + tempFile + "\" 2>&1";
        
        int result = std::system(fullCommand.c_str());
        
        // Read output immediately
        std::ifstream file(tempFile);
        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line)) {
                output.push_back(line);
            }
            file.close();
        }
        
        // DELETE THE TEMP FILE IMMEDIATELY
        DeleteFileA(tempFile.c_str());
        
        return result == 0;
    });
    
    auto status = future.wait_for(timeout);
    
    if (status == std::future_status::timeout) {
        DeleteFileA(tempFile.c_str());
        return false;
    }
    
    bool success = future.get();
    
    // Final cleanup
    DeleteFileA(tempFile.c_str());
    
    return success;
}