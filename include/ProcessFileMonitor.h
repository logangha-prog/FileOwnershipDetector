#pragma once

#include <windows.h>
#include <iostream>
#include <string>
#include <map>
#include <psapi.h>

class ProcessFileMonitor {
private:
    std::map<std::string, DWORD> fileToProcessMap;
    
public:
    // Monitor file system changes in real-time
    void startFileSystemMonitor(const std::string& directory);
    
    // Process file changes callback
    void processFileChanges(char* buffer, DWORD bytesReturned);
    
    // Get the currently active process
    DWORD getCurrentActiveProcess();
    
    // Get process name from PID
    std::string getProcessName(DWORD processId);
};