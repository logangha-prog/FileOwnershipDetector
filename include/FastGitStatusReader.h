#pragma once

#include <vector>
#include <string>
#include <chrono>

class FastGitStatusReader {
public:
    struct GitStatusOptions {
        int maxFiles;
        bool includeUntracked;
        bool includeIgnored;
        std::vector<std::string> pathFilters;
        std::chrono::milliseconds timeout;
        std::string repositoryPath;
        
        GitStatusOptions() : maxFiles(500), includeUntracked(true), includeIgnored(false), 
                           timeout(std::chrono::milliseconds(10000)), repositoryPath("") {}
    };
    
    // Fast git status reading with multiple strategies
    static std::vector<std::string> getChangedFiles(const GitStatusOptions& options = GitStatusOptions());
    
private:
    // Strategy 1: Optimized git command with timeout
    static std::vector<std::string> tryOptimizedGitCommand(const GitStatusOptions& options);
    
    // Strategy 2: Direct .git index parsing (if possible)
    static std::vector<std::string> tryDirectIndexParsing(const GitStatusOptions& options);
    
    // Strategy 3: File system watcher approach (like SourceTree)
    static std::vector<std::string> tryFileSystemApproach(const GitStatusOptions& options);
    
    // Helper: Execute command with timeout
    static bool executeCommandWithTimeout(const std::string& command, 
                                        std::vector<std::string>& output, 
                                        std::chrono::milliseconds timeout);
};