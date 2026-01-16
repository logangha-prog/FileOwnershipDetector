#pragma once

#include <string>
#include <vector>

class LineEndingAnalyzer {
public:
    enum LineEndingType {
        LF_ONLY,        // Unix-style (LF)
        CRLF_ONLY,      // Windows-style (CRLF)  
        MIXED,          // Mixed line endings
        NO_ENDINGS      // Empty or single line file
    };
    
    struct FileLineEndingInfo {
        std::string filepath;
        LineEndingType currentType;
        LineEndingType gitExpectedType;
        bool hasLineEndingOnlyChanges;
        int lfCount;
        int crlfCount;
        int mixedLines;
    };
    
    // Analyze a single file's line endings
    static FileLineEndingInfo analyzeFile(const std::string& filepath);
    
    // Check if Git change is only line ending differences
    static bool isLineEndingOnlyChange(const std::string& filepath);
    
    // Analyze all Git changes for line ending issues
    static std::vector<FileLineEndingInfo> analyzeGitChanges();
    
    // Fix line ending configuration
    static bool fixGitLineEndingConfig();
    
    // Normalize line endings in a file
    static bool normalizeFileLineEndings(const std::string& filepath, LineEndingType targetType);
    
private:
    static LineEndingType detectLineEndings(const std::string& content);
    static std::string lineEndingTypeToString(LineEndingType type);
};