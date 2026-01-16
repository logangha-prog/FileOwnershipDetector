#include <algorithm>
#include <string>
#include <vector>
#include <string>
#include <windows.h>
#include <iostream>
#include <fstream>
#include <cstdlib>

// Returns a temp file path in %TEMP% with the given base name
std::string getTempFilePath(const std::string& baseName) {
    char tempPath[MAX_PATH];
    GetTempPathA(MAX_PATH, tempPath);
    DWORD pid = GetCurrentProcessId();
    return std::string(tempPath) + baseName + "_" + std::to_string(pid) + ".tmp";
}

// Centralized file filtering logic
bool isFilteredFile(const std::string& filepath) {
    std::string lowerFile = filepath;
    std::transform(lowerFile.begin(), lowerFile.end(), lowerFile.begin(), ::tolower);
    // Skip 'nul', temp files, and Kony auto-generated files
    if (lowerFile == "nul") return true;
    if (lowerFile.find(".tmp") != std::string::npos) return true;
    if (lowerFile.find("branch_") != std::string::npos) return true;
    // Kony patterns
    std::vector<std::string> konyPatterns = {
        ".webmeta/", "headlessbuild.properties", "konyplugins.xml", "nativeapi.json", "projectproperties.json", "splashscreenproperties.json", "resources/customlibs/"
    };
    for (const auto& pattern : konyPatterns) {
        if (lowerFile.find(pattern) != std::string::npos) return true;
    }
    return false;
}

// Utility stubs for global use
bool setCurrentDirectory(const std::string& path) {
    return SetCurrentDirectoryA(path.c_str());
}

std::string getCurrentDirectory() {
    char buffer[MAX_PATH];
    DWORD len = GetCurrentDirectoryA(MAX_PATH, buffer);
    return std::string(buffer, len);
}

bool isGitRepository(const std::string& path) {
    std::string gitDir = path + "/.git";
    std::ifstream f(gitDir.c_str());
    return f.good();
}

void showUsage(const std::string& exeName) {
    std::cout << "Usage: " << exeName << " [options]" << std::endl;
    std::cout << "Options: --help, --commit, --auto-commit, --cleanup-manual, --preview-cleanup, --local-compare, --confidence, --repo, --branch, --quiet, --limit" << std::endl;
}

// Stub for PersonalChangeFilter::isKonyFile
bool isKonyFile(const std::string& filepath) {
    // Simple stub: treat files containing 'kony' as Kony files
    return filepath.find("kony") != std::string::npos;
}

// Stub for VPNUtils::VPNStatus VPNUtils::checkVPNConnection
// ...existing code...
#include "VPNUtils.h"

// Implementation of VPNUtils methods
VPNUtils::VPNStatus VPNUtils::checkVPNConnection(const std::string& repositoryPath) {
    VPNUtils::VPNStatus status;
    status.isConnected = false;
    status.errorMessage = "VPN check not implemented (stub)";
    status.remoteUrl = "";
    return status;
}

bool VPNUtils::testRemoteConnectivity(const std::string& repositoryPath, const std::string& remoteUrl) {
    // Remove trailing slash if present
    std::string cleanUrl = remoteUrl;
    if (!cleanUrl.empty() && cleanUrl.back() == '/') {
        cleanUrl.pop_back();
    }
    // Try to actually contact the remote by listing heads with SSL verification disabled
    std::string connectivityCommand = "git -C \"" + repositoryPath + "\" -c http.sslverify=false ls-remote --heads " + cleanUrl + " >nul 2>&1";
    std::cout << "🔍 DEBUG: Testing remote connectivity:" << std::endl;
    std::cout << "   Command: " << connectivityCommand << std::endl;
    int connectivityResult = std::system(connectivityCommand.c_str());
    std::cout << "   Result code: " << connectivityResult << std::endl;
    std::cout << "   VPN Connected: " << (connectivityResult == 0 ? "YES" : "NO") << std::endl;
    return (connectivityResult == 0);
}

// Ensure file ends with a closing brace if needed