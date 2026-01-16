#include "LineEndingAnalyzer.h"
#include <iostream>
#include <iomanip>

void showUsage(const char* programName) {
    std::cout << "Git Line Ending Analyzer & Fixer\n";
    std::cout << "================================\n\n";
    std::cout << "Usage: " << programName << " [OPTIONS]\n\n";
    std::cout << "Options:\n";
    std::cout << "  --analyze, -a       Analyze current line ending issues\n";
    std::cout << "  --fix-config, -fc   Fix Git line ending configuration\n";
    std::cout << "  --normalize, -n     Normalize all changed files to CRLF\n";
    std::cout << "  --help, -h          Show this help message\n\n";
    std::cout << "This tool helps identify and fix the 'LF will be replaced by CRLF' warnings\n";
    std::cout << "that cause SourceTree to show false file changes.\n\n";
}

void analyzeLineEndings() {
    std::cout << "Analyzing Git changes for line ending issues...\n";
    std::cout << "===============================================\n\n";
    
    auto results = LineEndingAnalyzer::analyzeGitChanges();
    
    if (results.empty()) {
        std::cout << "No changed files found.\n";
        return;
    }
    
    int lineEndingIssues = 0;
    int realChanges = 0;
    
    std::cout << std::left << std::setw(50) << "File" 
              << std::setw(15) << "Current" 
              << std::setw(15) << "Expected" 
              << "Issue\n";
    std::cout << std::string(90, '-') << "\n";
    
    for (const auto& info : results) {
        std::cout << std::left << std::setw(50) << info.filepath.substr(0, 47) + "..." 
                  << std::setw(15) << LineEndingAnalyzer::lineEndingTypeToString(info.currentType)
                  << std::setw(15) << LineEndingAnalyzer::lineEndingTypeToString(info.gitExpectedType);
        
        if (info.hasLineEndingOnlyChanges) {
            std::cout << "⚠️  LINE ENDING ONLY";
            lineEndingIssues++;
        } else {
            std::cout << "✅ Real content change";
            realChanges++;
        }
        std::cout << "\n";
    }
    
    std::cout << "\n" << std::string(90, '=') << "\n";
    std::cout << "Summary:\n";
    std::cout << "  📁 Total files analyzed: " << results.size() << "\n";
    std::cout << "  ⚠️  Line ending issues: " << lineEndingIssues << "\n";
    std::cout << "  ✅ Real content changes: " << realChanges << "\n\n";
    
    if (lineEndingIssues > 0) {
        std::cout << "🔧 SOLUTION:\n";
        std::cout << "   Run: " << "FileOwnershipDetector.exe --fix-config" << "\n";
        std::cout << "   This will configure Git to handle line endings properly.\n\n";
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        showUsage(argv[0]);
        std::cout << "Running analysis by default...\n\n";
        analyzeLineEndings();
        
        std::cout << "\nPress Enter to exit...";
        std::cin.get();
        return 0;
    }
    
    std::string arg = argv[1];
    
    if (arg == "--help" || arg == "-h") {
        showUsage(argv[0]);
        return 0;
    }
    else if (arg == "--analyze" || arg == "-a") {
        analyzeLineEndings();
    }
    else if (arg == "--fix-config" || arg == "-fc") {
        if (LineEndingAnalyzer::fixGitLineEndingConfig()) {
            std::cout << "\n✅ Git configuration updated successfully!\n";
            std::cout << "\nNext steps to clean up existing issues:\n";
            std::cout << "1. Run this tool again with --analyze to verify\n";
            std::cout << "2. If issues persist, run: git add --renormalize .\n";
            std::cout << "3. Then commit: git commit -m \"Normalize line endings\"\n";
        } else {
            std::cout << "\n❌ Failed to update Git configuration.\n";
            return 1;
        }
    }
    else if (arg == "--normalize" || arg == "-n") {
        std::cout << "Normalizing line endings in changed files...\n";
        
        auto results = LineEndingAnalyzer::analyzeGitChanges();
        int normalized = 0;
        
        for (const auto& info : results) {
            if (info.hasLineEndingOnlyChanges) {
                if (LineEndingAnalyzer::normalizeFileLineEndings(info.filepath, LineEndingAnalyzer::CRLF_ONLY)) {
                    std::cout << "✅ Normalized: " << info.filepath << "\n";
                    normalized++;
                } else {
                    std::cout << "❌ Failed: " << info.filepath << "\n";
                }
            }
        }
        
        std::cout << "\n📁 Normalized " << normalized << " files.\n";
        std::cout << "You may now commit these files - they should only show line ending changes.\n";
    }
    else {
        std::cout << "Unknown option: " << arg << "\n";
        showUsage(argv[0]);
        return 1;
    }
    
    std::cout << "\nPress Enter to exit...";
    std::cin.get();
    
    return 0;
}