#pragma once

#include <windows.h>
#include <aclapi.h>
#include <sddl.h>
#include <psapi.h>
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>

class WindowsFileOwnershipDetector {
private:
    std::string currentUserSID;
    std::map<DWORD, std::string> processCache;
    bool verboseMode;
    
public:
    struct FileOwnershipInfo {
        std::string filepath;
        std::string owner;
        std::vector<std::string> processesUsingFile;
        bool isUserOwned;
        bool hasKonyProcesses;
        FILETIME lastModified;
    };

    WindowsFileOwnershipDetector(bool verbose = false);
    
    // Get current user's SID
    void getCurrentUserSID();
    
    // Get file owner using Windows Security API
    std::string getFileOwner(const std::string& filepath);
    
    // Get process that has file handle open
    std::vector<DWORD> getProcessesWithFileOpen(const std::string& filepath);
    
    // Check if specific process has file open
    bool processHasFileOpen(DWORD processId, const std::string& filepath);
    
    // Get process name from PID
    std::string getProcessName(DWORD processId);
    
    // Main analysis function
    FileOwnershipInfo analyzeFile(const std::string& filepath);
};