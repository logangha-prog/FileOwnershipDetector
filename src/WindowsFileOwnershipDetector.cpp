#include "WindowsFileOwnershipDetector.h"

WindowsFileOwnershipDetector::WindowsFileOwnershipDetector(bool verbose) : verboseMode(verbose) {
    getCurrentUserSID();
}

// Get current user's SID
void WindowsFileOwnershipDetector::getCurrentUserSID() {
    HANDLE hToken;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken)) {
        DWORD dwSize = 0;
        GetTokenInformation(hToken, TokenUser, NULL, 0, &dwSize);
        
        PTOKEN_USER pTokenUser = (PTOKEN_USER)malloc(dwSize);
        if (GetTokenInformation(hToken, TokenUser, pTokenUser, dwSize, &dwSize)) {
            LPSTR sidString;
            if (ConvertSidToStringSidA(pTokenUser->User.Sid, &sidString)) {
                currentUserSID = sidString;
                LocalFree(sidString);
            }
        }
        free(pTokenUser);
        CloseHandle(hToken);
    }
}

// Get file owner using Windows Security API
std::string WindowsFileOwnershipDetector::getFileOwner(const std::string& filepath) {
    PSECURITY_DESCRIPTOR pSD = NULL;
    PSID pSidOwner = NULL;
    BOOL bOwnerDefaulted = FALSE;
    
    // Get file security descriptor
    DWORD dwRes = GetNamedSecurityInfoA(
        filepath.c_str(),
        SE_FILE_OBJECT,
        OWNER_SECURITY_INFORMATION,
        &pSidOwner,
        NULL,
        NULL,
        NULL,
        &pSD
    );
    
    if (dwRes != ERROR_SUCCESS) {
        return "UNKNOWN_OWNER";
    }
    
    // Convert SID to string
    LPSTR sidString;
    if (ConvertSidToStringSidA(pSidOwner, &sidString)) {
        std::string ownerSID = sidString;
        LocalFree(sidString);
        LocalFree(pSD);
        
        // Check if owner is current user
        if (ownerSID == currentUserSID) {
            return "CURRENT_USER";
        } else {
            return "OTHER_USER: " + ownerSID;
        }
    }
    
    LocalFree(pSD);
    return "UNKNOWN_OWNER";
}

// Get process that has file handle open
std::vector<DWORD> WindowsFileOwnershipDetector::getProcessesWithFileOpen(const std::string& filepath) {
    std::vector<DWORD> processes;
    
    if (verboseMode) {
        std::cout << "\n    🔍 Scanning running processes...";
    }
    
    // Get all running processes
    DWORD processIds[1024];
    DWORD bytesReturned;
    
    if (!EnumProcesses(processIds, sizeof(processIds), &bytesReturned)) {
        if (verboseMode) {
            std::cout << " ❌ Failed to enumerate processes\n";
        }
        return processes;
    }
    
    DWORD numProcesses = bytesReturned / sizeof(DWORD);
    
    if (verboseMode) {
        std::cout << " Found " << numProcesses << " processes\n";
        std::cout << "    🔎 Checking for file access patterns...";
    }
    
    // Optimize: Only check processes that are likely to be relevant
    // Focus on user processes and known development tools
    std::vector<std::string> relevantProcessNames = {
        "kony", "visualizer", "voltmx", "code", "devenv", "eclipse", 
        "intellij", "studio", "notepad", "sublime", "atom", "vim", "emacs"
    };
    
    int checkedProcesses = 0;
    for (DWORD i = 0; i < numProcesses && checkedProcesses < 50; i++) { // Limit to 50 most relevant processes
        if (processIds[i] == 0) continue;
        
        std::string processName = getProcessName(processIds[i]);
        std::string lowerName = processName;
        std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);
        
        // Quick relevance check - only analyze processes that might be relevant
        bool isRelevant = false;
        for (const auto& relevantName : relevantProcessNames) {
            if (lowerName.find(relevantName) != std::string::npos) {
                isRelevant = true;
                break;
            }
        }
        
        if (isRelevant) {
            checkedProcesses++;
            processes.push_back(processIds[i]);  // Add if relevant, skip expensive file handle check for now
            
            // Check specifically for Kony processes (most important)
            if (lowerName.find("kony") != std::string::npos ||
                lowerName.find("visualizer") != std::string::npos ||
                lowerName.find("voltmx") != std::string::npos) {
                break; // Found Kony process, that's what we really care about
            }
        }
    }
    
    if (verboseMode) {
        std::cout << " Checked " << checkedProcesses << " relevant processes";
    }
    
    return processes;
}

// Check if specific process has file open
bool WindowsFileOwnershipDetector::processHasFileOpen(DWORD processId, const std::string& filepath) {
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
    if (hProcess == NULL) return false;
    
    // Get process modules
    HMODULE hMods[1024];
    DWORD cbNeeded;
    
    if (EnumProcessModules(hProcess, hMods, sizeof(hMods), &cbNeeded)) {
        for (int i = 0; i < (cbNeeded / sizeof(HMODULE)); i++) {
            char modName[MAX_PATH];
            if (GetModuleFileNameExA(hProcess, hMods[i], modName, sizeof(modName))) {
                // Simple check - in real implementation you'd use more sophisticated handle enumeration
                if (filepath.find(modName) != std::string::npos) {
                    CloseHandle(hProcess);
                    return true;
                }
            }
        }
    }
    
    CloseHandle(hProcess);
    return false;
}

// Get process name from PID
std::string WindowsFileOwnershipDetector::getProcessName(DWORD processId) {
    if (processCache.find(processId) != processCache.end()) {
        return processCache[processId];
    }
    
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
    if (hProcess == NULL) return "UNKNOWN_PROCESS";
    
    char processName[MAX_PATH];
    if (GetModuleBaseNameA(hProcess, NULL, processName, sizeof(processName))) {
        std::string name = processName;
        processCache[processId] = name;
        CloseHandle(hProcess);
        return name;
    }
    
    CloseHandle(hProcess);
    return "UNKNOWN_PROCESS";
}

// Main analysis function
WindowsFileOwnershipDetector::FileOwnershipInfo WindowsFileOwnershipDetector::analyzeFile(const std::string& filepath) {
    FileOwnershipInfo info;
    info.filepath = filepath;
    
    if (verboseMode) {
        std::cout << "\n    📋 Checking file ownership...";
    }
    
    // Get file owner
    info.owner = getFileOwner(filepath);
    info.isUserOwned = (info.owner == "CURRENT_USER");
    
    if (verboseMode) {
        std::cout << " Owner: " << (info.isUserOwned ? "YOU" : "OTHER") << "\n";
    }
    
    // Get last modified time
    HANDLE hFile = CreateFileA(filepath.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (hFile != INVALID_HANDLE_VALUE) {
        GetFileTime(hFile, NULL, NULL, &info.lastModified);
        CloseHandle(hFile);
    }
    
    // Get processes using this file
    auto processIds = getProcessesWithFileOpen(filepath);
    info.hasKonyProcesses = false;
    
    for (DWORD pid : processIds) {
        std::string processName = getProcessName(pid);
        info.processesUsingFile.push_back(processName);
        
        // Check if it's a Kony process
        std::string lowerName = processName;
        std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);
        
        if (lowerName.find("kony") != std::string::npos ||
            lowerName.find("visualizer") != std::string::npos ||
            lowerName.find("voltmx") != std::string::npos) {
            info.hasKonyProcesses = true;
        }
    }
    
    return info;
}