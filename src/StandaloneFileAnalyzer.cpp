#include <windows.h>
#include <iostream>
#include <vector>
#include <string>
#include <filesystem>
#include <map>
#include <chrono>
#include <iomanip>
#include <shlwapi.h>
#include <psapi.h>

#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "advapi32.lib")

class StandaloneFileAnalyzer {
private:
    struct FileInfo {
        std::string path;
        FILETIME lastWriteTime;
        std::string owner;
        bool isRecentlyModified;
        std::string processName;
    };

    std::vector<FileInfo> analyzedFiles;
    
public:
    void analyzeDirectory(const std::string& dirPath) {
        std::cout << "🔍 Analyzing files in: " << dirPath << std::endl;
        std::cout << "📅 Looking for files modified in the last 7 days...\n" << std::endl;
        
        try {
            scanDirectoryRecursive(dirPath);
            displayResults();
        } catch (const std::exception& e) {
            std::cout << "❌ Error: " << e.what() << std::endl;
        }
    }

private:
    void scanDirectoryRecursive(const std::string& dirPath) {
        namespace fs = std::filesystem;
        
        try {
            for (const auto& entry : fs::recursive_directory_iterator(dirPath)) {
                if (entry.is_regular_file()) {
                    analyzeFile(entry.path().string());
                }
            }
        } catch (const fs::filesystem_error& e) {
            std::cout << "⚠️ Skipping inaccessible directory: " << e.what() << std::endl;
        }
    }
    
    void analyzeFile(const std::string& filePath) {
        HANDLE hFile = CreateFileA(
            filePath.c_str(),
            GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr
        );
        
        if (hFile == INVALID_HANDLE_VALUE) {
            return; // Skip inaccessible files
        }
        
        FileInfo info;
        info.path = filePath;
        
        // Get file modification time
        FILETIME ftCreate, ftAccess, ftWrite;
        if (GetFileTime(hFile, &ftCreate, &ftAccess, &ftWrite)) {
            info.lastWriteTime = ftWrite;
            info.isRecentlyModified = isRecentlyModified(ftWrite);
            
            if (info.isRecentlyModified) {
                info.owner = getFileOwnerInfo(filePath);
                info.processName = guessModifyingProcess(filePath);
                analyzedFiles.push_back(info);
            }
        }
        
        CloseHandle(hFile);
    }
    
    bool isRecentlyModified(const FILETIME& ft) {
        SYSTEMTIME st;
        FileTimeToSystemTime(&ft, &st);
        
        SYSTEMTIME currentSt;
        GetSystemTime(&currentSt);
        
        // Convert to time_t for easier calculation
        struct tm fileTm = {};
        fileTm.tm_year = st.wYear - 1900;
        fileTm.tm_mon = st.wMonth - 1;
        fileTm.tm_mday = st.wDay;
        fileTm.tm_hour = st.wHour;
        fileTm.tm_min = st.wMinute;
        fileTm.tm_sec = st.wSecond;
        
        struct tm currentTm = {};
        currentTm.tm_year = currentSt.wYear - 1900;
        currentTm.tm_mon = currentSt.wMonth - 1;
        currentTm.tm_mday = currentSt.wDay;
        currentTm.tm_hour = currentSt.wHour;
        currentTm.tm_min = currentSt.wMinute;
        currentTm.tm_sec = currentSt.wSecond;
        
        time_t fileTime = _mkgmtime(&fileTm);
        time_t currentTime = _mkgmtime(&currentTm);
        
        // Check if modified within last 7 days
        const time_t SEVEN_DAYS = 7 * 24 * 60 * 60;
        return (currentTime - fileTime) <= SEVEN_DAYS;
    }
    
    std::string getFileOwnerInfo(const std::string& filePath) {
        PSECURITY_DESCRIPTOR pSD = nullptr;
        PSID pSidOwner = nullptr;
        BOOL bOwnerDefaulted = FALSE;
        
        DWORD dwResult = GetNamedSecurityInfoA(
            filePath.c_str(),
            SE_FILE_OBJECT,
            OWNER_SECURITY_INFORMATION,
            &pSidOwner,
            nullptr,
            nullptr,
            nullptr,
            &pSD
        );
        
        if (dwResult == ERROR_SUCCESS && pSidOwner != nullptr) {
            char szName[256];
            char szDomain[256];
            DWORD cbName = sizeof(szName);
            DWORD cbDomain = sizeof(szDomain);
            SID_NAME_USE sidUse;
            
            if (LookupAccountSidA(nullptr, pSidOwner, szName, &cbName, szDomain, &cbDomain, &sidUse)) {
                std::string result = std::string(szDomain) + "\\" + std::string(szName);
                LocalFree(pSD);
                return result;
            }
        }
        
        if (pSD) LocalFree(pSD);
        return "UNKNOWN";
    }
    
    std::string guessModifyingProcess(const std::string& filePath) {
        std::string ext = std::filesystem::path(filePath).extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        
        // Map file extensions to likely processes
        if (ext == ".js" || ext == ".json" || ext == ".css" || ext == ".html") {
            return "🔧 KONY_IDE";
        } else if (ext == ".xml" || ext == ".properties" || ext == ".config") {
            return "🔧 KONY_IDE";
        } else if (ext == ".log" || ext == ".tmp" || ext == ".temp") {
            return "⚙️ SYSTEM";
        } else if (ext == ".java" || ext == ".kt" || ext == ".swift" || ext == ".m") {
            return "👤 USER_OR_IDE";
        } else if (ext == ".class" || ext == ".dex" || ext == ".apk" || ext == ".ipa") {
            return "🛠️ BUILD_TOOL";
        }
        
        return "❓ UNKNOWN";
    }
    
    void displayResults() {
        std::cout << "\n=== STANDALONE FILE ANALYSIS RESULTS ===" << std::endl;
        std::cout << "📊 Files modified in last 7 days: " << analyzedFiles.size() << std::endl;
        
        if (analyzedFiles.empty()) {
            std::cout << "\n✅ No recently modified files found!" << std::endl;
            std::cout << "   This suggests your repository is stable." << std::endl;
            return;
        }
        
        // Categorize files
        std::map<std::string, std::vector<FileInfo>> categories;
        for (const auto& file : analyzedFiles) {
            categories[file.processName].push_back(file);
        }
        
        std::cout << "\n💡 ANALYSIS BY CATEGORY:\n" << std::endl;
        
        for (const auto& [category, files] : categories) {
            std::cout << category << " (" << files.size() << " files)" << std::endl;
            
            for (size_t i = 0; i < std::min(files.size(), size_t(5)); i++) {
                const auto& file = files[i];
                std::cout << "   📄 " << std::filesystem::path(file.path).filename().string();
                
                // Convert FILETIME to readable format
                SYSTEMTIME st;
                FileTimeToSystemTime(&file.lastWriteTime, &st);
                std::cout << " (Modified: " << st.wMonth << "/" << st.wDay 
                         << " " << std::setfill('0') << std::setw(2) << st.wHour 
                         << ":" << std::setw(2) << st.wMinute << ")" << std::endl;
            }
            
            if (files.size() > 5) {
                std::cout << "   ... and " << (files.size() - 5) << " more files" << std::endl;
            }
            std::cout << std::endl;
        }
        
        std::cout << "💡 RECOMMENDATIONS:" << std::endl;
        std::cout << "   • If you see many 🔧 KONY_IDE files: These are IDE auto-changes" << std::endl;
        std::cout << "   • If you see ❓ UNKNOWN files: Likely line ending conversion issues" << std::endl;
        std::cout << "   • If you see 👤 USER files: These are your actual edits" << std::endl;
        std::cout << "   • Run: git config core.autocrlf true (to fix line endings)" << std::endl;
    }
};

int main(int argc, char* argv[]) {
    std::cout << "🚀 Standalone File Analyzer (No Git Required)" << std::endl;
    std::cout << "=============================================" << std::endl;
    
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " <directory_path>" << std::endl;
        std::cout << "Example: " << argv[0] << " \"C:\\MyProject\"" << std::endl;
        return 1;
    }
    
    std::string dirPath = argv[1];
    std::cout << "🎯 Target: " << dirPath << std::endl;
    std::cout << "⏰ Mode: Analyze files modified in last 7 days" << std::endl;
    std::cout << "🔒 No VPN/Git required - Direct file analysis\n" << std::endl;
    
    StandaloneFileAnalyzer analyzer;
    analyzer.analyzeDirectory(dirPath);
    
    std::cout << "\nPress Enter to exit..." << std::endl;
    std::cin.get();
    return 0;
}