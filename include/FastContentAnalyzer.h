#pragma once

#include <string>
#include <vector>
#include <regex>

class FastContentAnalyzer {
public:
    enum ChangeType {
        LINE_ENDINGS_ONLY,
        REAL_CONTENT_CHANGE, 
        NEW_FILE,
        DELETED_FILE,
        ANALYSIS_ERROR
    };
    
    enum FileCategory {
        USER_LIKELY,        // Files typically edited by users
        KONY_GENERATED,     // Kony-generated files
        UNKNOWN_CATEGORY
    };
    
    struct FileAnalysis {
        std::string filepath;
        std::string gitStatus;
        ChangeType changeType;
        FileCategory category;
        bool hasRealChanges;
        std::string description;
    };
    
    // Main analysis function
    static std::vector<FileAnalysis> analyzeAllChanges();
    
    // Individual file analysis
    static FileAnalysis analyzeFile(const std::string& gitStatus, const std::string& filepath);
    
    // Content comparison
    static ChangeType compareFileContents(const std::string& filepath);
    
    // File categorization
    static FileCategory categorizeFile(const std::string& filepath);
    
    // Display results
    static void displayResults(const std::vector<FileAnalysis>& results);
    
private:
    // Utility functions
    static std::string normalizeLineEndings(const std::string& content);
    static std::string getGitIndexContent(const std::string& filepath);
    static std::string readFileContent(const std::string& filepath);
    static std::vector<std::string> getGitStatusLines();
    static std::string executeGitCommand(const std::string& command);
    
    // Pattern matching
    static bool matchesAnyPattern(const std::string& filepath, const std::vector<std::regex>& patterns);
    
    // Static pattern collections
    static const std::vector<std::regex> konyPatterns;
    static const std::vector<std::regex> userPatterns;
};