#include "VPNUtils.h"
#include "FastContentAnalyzer.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <chrono>
#include <iomanip>
#include <sys/stat.h>

// Define static pattern collections
const std::vector<std::regex> FastContentAnalyzer::konyPatterns = {
    std::regex(R"(.*ControllerActions\.js$)", std::regex_constants::icase),
    std::regex(R"(\.webmeta/.*)", std::regex_constants::icase),
    std::regex(R"(studioactions/.*)", std::regex_constants::icase),
    std::regex(R"(.*/modules/require/.*)", std::regex_constants::icase),
    std::regex(R"(HeadlessBuild\.properties$)", std::regex_constants::icase),
    std::regex(R"(projectProperties\.json$)", std::regex_constants::icase),
    std::regex(R"(konyplugins\.xml$)", std::regex_constants::icase),
    std::regex(R"(nativeapi\.json$)", std::regex_constants::icase),
    std::regex(R"(splashscreenproperties\.json$)", std::regex_constants::icase),
    std::regex(R"(resources/customlibs/.*)", std::regex_constants::icase)
};

const std::vector<std::regex> FastContentAnalyzer::userPatterns = {
    std::regex(R"(.*\.md$)", std::regex_constants::icase),
    std::regex(R"(.*\.txt$)", std::regex_constants::icase),
    std::regex(R"(.*README.*)", std::regex_constants::icase),
    std::regex(R"(.*\.gitignore$)", std::regex_constants::icase),
    std::regex(R"(.*\.yml$)", std::regex_constants::icase),
    std::regex(R"(.*\.yaml$)", std::regex_constants::icase),
    std::regex(R"(.*\.html$)", std::regex_constants::icase),
    std::regex(R"(.*\.css$)", std::regex_constants::icase),
    std::regex(R"(.*\.scss$)", std::regex_constants::icase)
};

std::vector<FastContentAnalyzer::FileAnalysis> FastContentAnalyzer::analyzeAllChanges() {
    auto start = std::chrono::high_resolution_clock::now();
    
    std::cout << "🚀 Fast Content Analyzer (C++ High Performance)\n";
    std::cout << "===============================================\n\n";
    std::cout << "📊 Retrieving Git status...\n";
    
    auto gitStatusLines = getGitStatusLines();
    
    if (gitStatusLines.empty()) {
        std::cout << "No changed files found.\n";
        return {};
    }
    
    std::cout << "📁 Found " << gitStatusLines.size() << " changed files\n";
    std::cout << "⚡ Analyzing content at high speed...\n\n";
    
    std::vector<FileAnalysis> results;
    results.reserve(gitStatusLines.size());
    
    for (size_t i = 0; i < gitStatusLines.size(); i++) {
        const std::string& line = gitStatusLines[i];
        
        if (line.length() >= 3) {
            std::string status = line.substr(0, 2);
            std::string filepath = line.substr(3);
            
            // Show progress for large numbers of files
            if (gitStatusLines.size() > 50 && (i + 1) % 25 == 0) {
                double progress = ((double)(i + 1) / gitStatusLines.size()) * 100.0;
                std::cout << "⚡ Progress: " << std::fixed << std::setprecision(1) 
                         << progress << "% (" << (i + 1) << "/" << gitStatusLines.size() << ")\n";
            }
            
            results.push_back(analyzeFile(status, filepath));
        }
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    std::cout << "✅ Analysis completed in " << duration.count() << "ms\n";
    auto durationMs = duration.count();
    if (durationMs > 0) {
        std::cout << "⚡ Performance: " << (gitStatusLines.size() * 1000 / durationMs) 
                  << " files/second\n";
    }
    std::cout << "\n";
    
    return results;
}

FastContentAnalyzer::FileAnalysis FastContentAnalyzer::analyzeFile(const std::string& gitStatus, const std::string& filepath) {
    FileAnalysis analysis;
    analysis.filepath = filepath;
    analysis.gitStatus = gitStatus;
    analysis.category = categorizeFile(filepath);
    
    // Handle different Git status codes
    if (gitStatus[0] == 'A' || gitStatus[1] == 'A') {
        analysis.changeType = NEW_FILE;
        analysis.hasRealChanges = true;
        analysis.description = "New file";
    }
    else if (gitStatus[0] == 'D' || gitStatus[1] == 'D') {
        analysis.changeType = DELETED_FILE;
        analysis.hasRealChanges = true;
        analysis.description = "Deleted file";
    }
    else if (gitStatus[0] == 'M' || gitStatus[1] == 'M' || 
             gitStatus[0] == 'R' || gitStatus[1] == 'R') {
        // Modified or renamed file - need content analysis
        analysis.changeType = compareFileContents(filepath);
        analysis.hasRealChanges = (analysis.changeType != LINE_ENDINGS_ONLY);
        
        switch (analysis.changeType) {
            case LINE_ENDINGS_ONLY:
                analysis.description = "Line endings only (LF ↔ CRLF)";
                break;
            case REAL_CONTENT_CHANGE:
                analysis.description = "Real content changes";
                break;
            default:
                analysis.description = "Modified file";
                break;
        }
    }
    else {
        analysis.changeType = ANALYSIS_ERROR;
        analysis.hasRealChanges = true;
        analysis.description = "Unknown status: " + gitStatus;
    }
    
    return analysis;
}

FastContentAnalyzer::ChangeType FastContentAnalyzer::compareFileContents(const std::string& filepath) {
    try {
        // Get content from Git index (last committed version)
        std::string indexContent = getGitIndexContent(filepath);
        
        // Get current working directory content
        std::string currentContent = readFileContent(filepath);
        
        if (indexContent.empty() && !currentContent.empty()) {
            return NEW_FILE;
        }
        
        if (currentContent.empty() && !indexContent.empty()) {
            return DELETED_FILE;
        }
        
        // Normalize line endings for comparison
        std::string normalizedIndex = normalizeLineEndings(indexContent);
        std::string normalizedCurrent = normalizeLineEndings(currentContent);
        
        if (normalizedIndex == normalizedCurrent) {
            return LINE_ENDINGS_ONLY;
        }
        else {
            return REAL_CONTENT_CHANGE;
        }
    }
    catch (...) {
        return ANALYSIS_ERROR;
    }
}

FastContentAnalyzer::FileCategory FastContentAnalyzer::categorizeFile(const std::string& filepath) {
    // Check Kony patterns first (more specific)
    if (matchesAnyPattern(filepath, konyPatterns)) {
        return KONY_GENERATED;
    }
    
    // Check user patterns
    if (matchesAnyPattern(filepath, userPatterns)) {
        return USER_LIKELY;
    }
    
    return UNKNOWN_CATEGORY;
}

void FastContentAnalyzer::displayResults(const std::vector<FileAnalysis>& results) {
    if (results.empty()) {
        std::cout << "No files to analyze.\n";
        return;
    }
    
    // Categorize results
    std::vector<FileAnalysis> lineEndingOnly;
    std::vector<FileAnalysis> userLikelyChanges;
    std::vector<FileAnalysis> konyChanges;
    std::vector<FileAnalysis> otherChanges;
    
    for (const auto& file : results) {
        if (!file.hasRealChanges) {
            lineEndingOnly.push_back(file);
        }
        else {
            switch (file.category) {
                case USER_LIKELY:
                    userLikelyChanges.push_back(file);
                    break;
                case KONY_GENERATED:
                    konyChanges.push_back(file);
                    break;
                default:
                    otherChanges.push_back(file);
                    break;
            }
        }
    }
    
    // Display categorized results
    if (!lineEndingOnly.empty()) {
        std::cout << "🟡 LINE ENDING CHANGES ONLY (" << lineEndingOnly.size() << " files):\n";
        std::cout << "   These are NOT real changes - just LF/CRLF differences\n";
        for (const auto& file : lineEndingOnly) {
            std::cout << "   [" << file.gitStatus << "] " << file.filepath << "\n";
        }
        std::cout << "\n";
    }
    
    if (!userLikelyChanges.empty()) {
        std::cout << "🟢 LIKELY YOUR REAL CHANGES (" << userLikelyChanges.size() << " files):\n";
        for (const auto& file : userLikelyChanges) {
            std::cout << "   [" << file.gitStatus << "] " << file.filepath 
                     << " (" << file.description << ")\n";
        }
        std::cout << "\n";
    }
    
    if (!konyChanges.empty()) {
        std::cout << "🔴 LIKELY KONY-GENERATED CHANGES (" << konyChanges.size() << " files):\n";
        for (const auto& file : konyChanges) {
            std::cout << "   [" << file.gitStatus << "] " << file.filepath 
                     << " (" << file.description << ")\n";
        }
        std::cout << "\n";
    }
    
    if (!otherChanges.empty()) {
        std::cout << "❓ OTHER REAL CHANGES (" << otherChanges.size() << " files):\n";
        for (const auto& file : otherChanges) {
            std::cout << "   [" << file.gitStatus << "] " << file.filepath 
                     << " (" << file.description << ")\n";
        }
        std::cout << "\n";
    }
    
    // Summary
    std::cout << "=" << std::string(60, '=') << "\n";
    std::cout << "SUMMARY:\n";
    std::cout << "  📁 Total files: " << results.size() << "\n";
    std::cout << "  🟡 Line ending only: " << lineEndingOnly.size() << "\n";
    std::cout << "  🟢 Your likely changes: " << userLikelyChanges.size() << "\n";
    std::cout << "  🔴 Kony-generated: " << konyChanges.size() << "\n";
    std::cout << "  ❓ Other changes: " << otherChanges.size() << "\n\n";
    
    if (!lineEndingOnly.empty()) {
        std::cout << "💡 TIP: Line ending changes can be safely ignored.\n";
        std::cout << "   SourceTree shows them as changes, but they don't affect functionality.\n\n";
    }
    
    if (!userLikelyChanges.empty()) {
        std::cout << "🎯 RECOMMENDED FOR COMMIT:\n";
        for (const auto& file : userLikelyChanges) {
            std::cout << "   git add \"" << file.filepath << "\"\n";
        }
        std::cout << "   git commit -m \"Your commit message\"\n\n";
    }
}

// Utility function implementations
std::string FastContentAnalyzer::normalizeLineEndings(const std::string& content) {
    std::string normalized;
    normalized.reserve(content.size());
    
    for (size_t i = 0; i < content.size(); i++) {
        if (content[i] == '\r') {
            if (i + 1 < content.size() && content[i + 1] == '\n') {
                normalized += '\n';  // Convert CRLF to LF
                i++;  // Skip the \n
            } else {
                normalized += '\n';  // Convert standalone CR to LF
            }
        } else {
            normalized += content[i];
        }
    }
    
    return normalized;
}

std::string FastContentAnalyzer::getGitIndexContent(const std::string& filepath) {
    std::string command = "git show HEAD:\"" + filepath + "\"";
    return executeGitCommand(command);
}

std::string FastContentAnalyzer::readFileContent(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return "";
    }
    
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

std::vector<std::string> FastContentAnalyzer::getGitStatusLines() {
    std::string output = executeGitCommand("git status --porcelain");
    std::vector<std::string> lines;
    std::istringstream iss(output);
    std::string line;
    
    while (std::getline(iss, line)) {
        if (!line.empty()) {
            lines.push_back(line);
        }
    }
    
    return lines;
}

std::string FastContentAnalyzer::executeGitCommand(const std::string& command) {
    // Use system() with output redirection for Windows compatibility
    std::string tempFile = getTempFilePath("temp_git_output.txt");
    std::string fullCommand = command + " > " + tempFile + " 2>nul";
    
    int result = std::system(fullCommand.c_str());
    
    if (result != 0) {
        std::remove(tempFile.c_str());
        return "";
    }
    
    // Read the output file
    std::ifstream file(tempFile);
    if (!file.is_open()) {
        std::remove(tempFile.c_str());
        return "";
    }
    
    std::string output;
    std::string line;
    while (std::getline(file, line)) {
        output += line + "\n";
    }
    
    file.close();
    std::remove(tempFile.c_str());
    
    return output;
}

bool FastContentAnalyzer::matchesAnyPattern(const std::string& filepath, const std::vector<std::regex>& patterns) {
    for (const auto& pattern : patterns) {
        if (std::regex_match(filepath, pattern)) {
            return true;
        }
    }
    return false;
}