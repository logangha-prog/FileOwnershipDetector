#include "FastContentAnalyzer.h"
#include <iostream>

void showUsage(const char* programName) {
    std::cout << "Fast Git Content Analyzer (High Performance C++)\n";
    std::cout << "===============================================\n\n";
    std::cout << "Usage: " << programName << " [OPTIONS]\n\n";
    std::cout << "This tool quickly analyzes Git changes to distinguish:\n";
    std::cout << "  🟡 Line ending changes (LF ↔ CRLF) - Can be ignored\n"; 
    std::cout << "  🟢 Your real changes - Should be committed\n";
    std::cout << "  🔴 Kony-generated changes - Review carefully\n\n";
    std::cout << "Options:\n";
    std::cout << "  --help, -h    Show this help message\n\n";
    std::cout << "Performance: Analyzes hundreds of files in milliseconds!\n";
    std::cout << "Safe for shared repositories - doesn't change any Git settings.\n\n";
}

int main(int argc, char* argv[]) {
    // Check for help argument
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            showUsage(argv[0]);
            return 0;
        }
    }
    
    try {
        // Perform the analysis
        auto results = FastContentAnalyzer::analyzeAllChanges();
        
        // Display results
        FastContentAnalyzer::displayResults(results);
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    std::cout << "Press Enter to exit...";
    std::cin.get();
    
    return 0;
}