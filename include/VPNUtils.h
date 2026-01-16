#pragma once
#include <string>
bool isFilteredFile(const std::string& filepath);
#include <windows.h>
// Returns the full path for a temp file in the Windows temp directory
#include <string>
std::string getTempFilePath(const std::string& filename);
#pragma once

#include <string>

class VPNUtils {
public:
    struct VPNStatus {
        bool isConnected;
        std::string remoteUrl;
        std::string errorMessage;
    };
    
    // Check if VPN is connected and we can access the Git remote
    static VPNStatus checkVPNConnection(const std::string& repositoryPath);
    
private:
    // Helper function to test remote connectivity
    static bool testRemoteConnectivity(const std::string& repositoryPath, const std::string& remoteUrl);
};