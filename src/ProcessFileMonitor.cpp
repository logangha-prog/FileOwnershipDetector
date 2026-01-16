#include "ProcessFileMonitor.h"

// Monitor file system changes in real-time
void ProcessFileMonitor::startFileSystemMonitor(const std::string& directory) {
    HANDLE hDir = CreateFileA(
        directory.c_str(),
        GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,
        NULL
    );
    
    if (hDir == INVALID_HANDLE_VALUE) return;
    
    char buffer[1024];
    DWORD bytesReturned;
    
    while (true) {
        if (ReadDirectoryChangesW(
            hDir,
            buffer,
            sizeof(buffer),
            TRUE, // Watch subdirectories
            FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_CREATION,
            &bytesReturned,
            NULL,
            NULL
        )) {
            processFileChanges(buffer, bytesReturned);
        }
    }
    
    CloseHandle(hDir);
}

void ProcessFileMonitor::processFileChanges(char* buffer, DWORD bytesReturned) {
    FILE_NOTIFY_INFORMATION* pNotify = (FILE_NOTIFY_INFORMATION*)buffer;
    
    do {
        std::wstring filename(pNotify->FileName, pNotify->FileNameLength / sizeof(WCHAR));
        std::string filenameA(filename.begin(), filename.end());
        
        // Get the process that made this change
        DWORD modifyingProcess = getCurrentActiveProcess();
        fileToProcessMap[filenameA] = modifyingProcess;
        
        std::cout << "File changed: " << filenameA 
                  << " by process: " << getProcessName(modifyingProcess) << std::endl;
        
        if (pNotify->NextEntryOffset == 0) break;
        pNotify = (FILE_NOTIFY_INFORMATION*)((char*)pNotify + pNotify->NextEntryOffset);
    } while (true);
}

DWORD ProcessFileMonitor::getCurrentActiveProcess() {
    // Get the currently active process (foreground window's process)
    HWND hwnd = GetForegroundWindow();
    DWORD processId;
    GetWindowThreadProcessId(hwnd, &processId);
    return processId;
}

std::string ProcessFileMonitor::getProcessName(DWORD processId) {
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
    if (hProcess == NULL) return "UNKNOWN";
    
    char processName[MAX_PATH];
    if (GetModuleBaseNameA(hProcess, NULL, processName, sizeof(processName))) {
        CloseHandle(hProcess);
        return processName;
    }
    
    CloseHandle(hProcess);
    return "UNKNOWN";
}