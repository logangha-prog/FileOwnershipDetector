#pragma once

#include "WindowsFileOwnershipDetector.h"
#include <vector>
#include <string>

class OSLevelChangeDetector {
public:
    enum ChangeSource {
        USER_CHANGE,        // File owned by user, modified by user process
        KONY_CHANGE,       // Modified by Kony process
        SYSTEM_CHANGE,     // Modified by system process
        UNKNOWN_CHANGE
    };
    
    struct ChangeAnalysis {
        std::string filepath;
        ChangeSource source;
        std::string ownerInfo;
        std::string modifyingProcess;
        double confidence;
    };
    
    // Analyze a single file change
    ChangeAnalysis analyzeFileChange(const std::string& filepath, bool verbose = false);
    
    // Analyze all git changes
    std::vector<ChangeAnalysis> analyzeAllGitChanges(bool quietMode = false, int maxFiles = 500, const std::string& repositoryPath = "");
    
    // Display analysis results
    void displayResults(const std::vector<ChangeAnalysis>& results);
    
    // Get git changed files (helper function)
    std::vector<std::string> getGitChangedFiles(int maxFiles = 500, const std::string& repositoryPath = "");
    
    // Git cleanup methods
    bool discardAllChanges(const std::string& repositoryPath = "", bool quietMode = false);
    bool removeUntrackedFiles(const std::string& repositoryPath = "", bool quietMode = false);
    bool performFullCleanup(const std::string& repositoryPath = "", bool quietMode = false);
    
    // Get lists of files to be cleaned up
    std::vector<std::string> getModifiedFiles(const std::string& repositoryPath = "");
    std::vector<std::string> getUntrackedFiles(const std::string& repositoryPath = "");
    
private:
    std::string sourceToString(ChangeSource source);
    bool isUserEditingProcess(const std::string& processName);
    bool isDevelopmentToolProcess(const std::string& processName);
    void adjustConfidenceByFilePattern(ChangeAnalysis& analysis);
    bool shouldAnalyzeFile(const std::string& filepath);
    bool hasUncommittedLocalChanges(const std::string& filepath);
    void adjustConfidenceByTimestamp(std::vector<ChangeAnalysis>& results);
};