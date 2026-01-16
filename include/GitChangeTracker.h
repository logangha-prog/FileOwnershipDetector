#pragma once

#include <string>
#include <vector>
#include <chrono>

class GitChangeTracker {
public:
    enum ChangeOrigin {
        USER_EDIT,          // Changes made after last known tool operation
        KONY_GENERATED,     // Changes detected as tool-generated
        MIXED_CHANGES,      // Mix of user and tool changes
        UNKNOWN_ORIGIN
    };
    
    struct ChangeInfo {
        std::string filepath;
        ChangeOrigin origin;
        std::chrono::system_clock::time_point lastModified;
        std::string lastKnownOperation;
        double confidence;
    };
    
    // Main analysis methods
    std::vector<ChangeInfo> analyzeChanges();
    
    // Tool operation tracking
    void markKonyOperationStart();
    void markKonyOperationEnd(const std::string& operationType);
    
    // Baseline management
    bool createBaselineCommit(const std::string& message);
    std::string getLastBaselineCommit();
    
    // Change analysis
    std::vector<std::string> getChangesSinceBaseline();
    bool isFilePatternKonyGenerated(const std::string& filepath);
    
private:
    std::string getGitConfigValue(const std::string& key);
    void setGitConfigValue(const std::string& key, const std::string& value);
    bool executeGitCommand(const std::string& command, std::string& output);
    
    // Configuration keys for storing state in git config
    static const std::string LAST_BASELINE_KEY;
    static const std::string LAST_KONY_OPERATION_KEY;
};