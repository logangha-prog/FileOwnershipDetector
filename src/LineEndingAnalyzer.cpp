#include "LineEndingAnalyzer.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <cstdlib>
#include <cstdio>
#include <windows.h>


LineEndingAnalyzer::FileLineEndingInfo LineEndingAnalyzer::analyzeFile(const std::string& filepath) {
    FileLineEndingInfo info;
    info.filepath = filepath;
    info.lfCount = 0;
    info.crlfCount = 0;
    info.mixedLines = 0;
    info.hasLineEndingOnlyChanges = false;
    
    // Read file content
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        info.currentType = NO_ENDINGS;
        info.gitExpectedType = NO_ENDINGS;
        return info;
    }
    
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    
    // Analyze line endings
    info.currentType = detectLineEndings(content);
    
    // Count line endings
    size_t pos = 0;
    while (pos < content.length()) {
        if (content[pos] == '\r' && pos + 1 < content.length() && content[pos + 1] == '\n') {
            info.crlfCount++;
            pos += 2;
        } else if (content[pos] == '\n') {
            info.lfCount++;
            pos++;
        } else {
            pos++;
        }
    }
    
    // Determine if there are mixed line endings
    if (info.lfCount > 0 && info.crlfCount > 0) {
        info.mixedLines = std::min(info.lfCount, info.crlfCount);
        info.currentType = MIXED;
    }
    
    // For Windows, Git typically expects CRLF
    info.gitExpectedType = CRLF_ONLY;
    
    // Check if this is likely a line-ending-only change
    info.hasLineEndingOnlyChanges = (info.currentType == LF_ONLY && info.gitExpectedType == CRLF_ONLY) ||
                                   (info.currentType == MIXED);
    
    return info;
}

bool LineEndingAnalyzer::isLineEndingOnlyChange(const std::string& filepath) {
    auto info = analyzeFile(filepath);
    return info.hasLineEndingOnlyChanges;
}

std::vector<LineEndingAnalyzer::FileLineEndingInfo> LineEndingAnalyzer::analyzeGitChanges() {
    std::vector<FileLineEndingInfo> results;
    
    // Get list of changed files from git using a temp file in %TEMP%
    char tempPath[MAX_PATH];
    GetTempPathA(MAX_PATH, tempPath);
    std::string tempFile = std::string(tempPath) + "git_status_" + std::to_string(GetCurrentProcessId()) + ".tmp";
    std::string command = "git status --porcelain > \"" + tempFile + "\" 2>nul";
    int result = std::system(command.c_str());
    if (result != 0) {
        std::cerr << "Error: Could not execute git command\n";
        return results;
    }
    std::vector<std::string> changedFiles;
    std::ifstream file(tempFile);
    std::string line;
    while (std::getline(file, line)) {
        if (line.length() > 3) {
            std::string filename = line.substr(3);
            if (!filename.empty() && filename.back() == '\n') {
                filename.pop_back();
            }
            changedFiles.push_back(filename);
        }
    }
    file.close();
    std::remove(tempFile.c_str());
    
    // Analyze each changed file
    for (const auto& filepath : changedFiles) {
        std::ifstream testfile(filepath);
        if (testfile.good()) {
            auto info = analyzeFile(filepath);
            results.push_back(info);
        }
    }
    
    return results;
}

bool LineEndingAnalyzer::fixGitLineEndingConfig() {
    std::cout << "Configuring Git to handle line endings properly...\n";
    
    // Set Git configuration to handle line endings automatically
    std::vector<std::string> commands = {
        "git config core.autocrlf true",           // Auto-convert LF to CRLF on checkout, CRLF to LF on commit
        "git config core.safecrlf warn",           // Warn about irreversible CRLF conversions  
        "git config core.eol crlf"                 // Use CRLF for working directory
    };
    
    bool success = true;
    for (const auto& cmd : commands) {
        std::cout << "Executing: " << cmd << std::endl;
        int result = std::system(cmd.c_str());
        if (result != 0) {
            std::cerr << "Warning: Command failed: " << cmd << std::endl;
            success = false;
        }
    }
    
    if (success) {
        std::cout << "✅ Git line ending configuration updated successfully!\n";
        std::cout << "\nRecommended next steps:\n";
        std::cout << "1. Run: git add --renormalize .\n";
        std::cout << "2. Run: git commit -m \"Normalize line endings\"\n";
    }
    
    return success;
}

bool LineEndingAnalyzer::normalizeFileLineEndings(const std::string& filepath, LineEndingType targetType) {
    std::ifstream inFile(filepath, std::ios::binary);
    if (!inFile.is_open()) {
        return false;
    }
    
    std::string content((std::istreambuf_iterator<char>(inFile)), std::istreambuf_iterator<char>());
    inFile.close();
    
    // Normalize to target line endings
    std::string normalized;
    normalized.reserve(content.length() + content.length() / 10); // Reserve extra space for CRLF expansion
    
    for (size_t i = 0; i < content.length(); i++) {
        if (content[i] == '\r' && i + 1 < content.length() && content[i + 1] == '\n') {
            // CRLF found
            if (targetType == CRLF_ONLY) {
                normalized += "\r\n";
            } else {
                normalized += '\n';
            }
            i++; // Skip the \n
        } else if (content[i] == '\n') {
            // LF only
            if (targetType == CRLF_ONLY) {
                normalized += "\r\n";
            } else {
                normalized += '\n';
            }
        } else {
            normalized += content[i];
        }
    }
    
    // Write normalized content back
    std::ofstream outFile(filepath, std::ios::binary);
    if (!outFile.is_open()) {
        return false;
    }
    
    outFile << normalized;
    outFile.close();
    
    return true;
}

LineEndingAnalyzer::LineEndingType LineEndingAnalyzer::detectLineEndings(const std::string& content) {
    bool hasCRLF = false;
    bool hasLF = false;
    
    for (size_t i = 0; i < content.length(); i++) {
        if (content[i] == '\r' && i + 1 < content.length() && content[i + 1] == '\n') {
            hasCRLF = true;
            i++; // Skip the \n
        } else if (content[i] == '\n') {
            hasLF = true;
        }
    }
    
    if (hasCRLF && hasLF) {
        return MIXED;
    } else if (hasCRLF) {
        return CRLF_ONLY;
    } else if (hasLF) {
        return LF_ONLY;
    } else {
        return NO_ENDINGS;
    }
}

std::string LineEndingAnalyzer::lineEndingTypeToString(LineEndingType type) {
    switch (type) {
        case LF_ONLY: return "LF (Unix)";
        case CRLF_ONLY: return "CRLF (Windows)";
        case MIXED: return "Mixed";
        case NO_ENDINGS: return "None";
        default: return "Unknown";
    }
}