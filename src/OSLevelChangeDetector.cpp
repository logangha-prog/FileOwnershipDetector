#include "OSLevelChangeDetector.h"
#include "FastGitStatusReader.h"
#include "VPNUtils.h"
#include <iostream>
#include <cstdlib>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <set>
#include <algorithm>
#include <map>
#include <fstream>
#include <windows.h>
#include <process.h>

OSLevelChangeDetector::ChangeAnalysis OSLevelChangeDetector::analyzeFileChange(const std::string& filepath, bool verbose) {
    WindowsFileOwnershipDetector detector(verbose);
    ChangeAnalysis analysis;
    
    analysis.filepath = filepath;
    
    // Get file ownership info
    auto ownershipInfo = detector.analyzeFile(filepath);
    analysis.ownerInfo = ownershipInfo.owner;
    
    // Get modifying process info
    if (!ownershipInfo.processesUsingFile.empty()) {
        analysis.modifyingProcess = ownershipInfo.processesUsingFile[0];
    }
    
    // Enhanced logic to classify changes based on process and file characteristics
    if (ownershipInfo.hasKonyProcesses) {
        analysis.source = KONY_CHANGE;
        analysis.confidence = 0.9;
    } else if (isUserEditingProcess(analysis.modifyingProcess)) {
        // Files modified by text editors/user processes get high confidence
        analysis.source = USER_CHANGE;
        analysis.confidence = 0.95;
    } else if (isDevelopmentToolProcess(analysis.modifyingProcess)) {
        // Files modified by IDEs/dev tools are likely tool-generated
        analysis.source = KONY_CHANGE;
        analysis.confidence = 0.85;
    } else if (ownershipInfo.isUserOwned) {
        // User-owned file but unknown process - medium confidence
        analysis.source = USER_CHANGE;
        analysis.confidence = 0.6;
    } else {
        analysis.source = UNKNOWN_CHANGE;
        analysis.confidence = 0.3;
    }
    
    // Adjust confidence based on file patterns
    adjustConfidenceByFilePattern(analysis);
    
    return analysis;
}

std::vector<OSLevelChangeDetector::ChangeAnalysis> OSLevelChangeDetector::analyzeAllGitChanges(bool quietMode, int maxFiles, const std::string& repositoryPath) {
    std::vector<ChangeAnalysis> results;
    
    if (!quietMode) {
        std::cout << "Retrieving list of changed files from Git...\n";
    }
    
    // Get git changed files
    auto changedFiles = getGitChangedFiles(maxFiles, repositoryPath);
    
    if (changedFiles.empty()) {
        std::cout << "No changed files found in Git repository.\n";
        return results;
    }

    // Check VPN connection using shared utility
    VPNUtils::VPNStatus vpnStatus = VPNUtils::checkVPNConnection(repositoryPath);
    bool hasRemoteAccess = vpnStatus.isConnected;

    // Only print file list if we have VPN access OR if in quiet mode with VPN
    if (!quietMode && hasRemoteAccess) {
        std::cout << "Found " << changedFiles.size() << " changed file(s) to analyze:\n";
        for (size_t i = 0; i < changedFiles.size(); i++) {
            std::cout << "  " << (i + 1) << ". " << changedFiles[i] << "\n";
        }
    } else if (!quietMode && !hasRemoteAccess) {
        std::cout << "Found " << changedFiles.size() << " changed files (list hidden - VPN required for full analysis)\n";
    }
    
    // If no remote access, skip OS-level analysis but still return files for personal analysis
    if (!hasRemoteAccess) {
        std::cout << "\n❌ OS-LEVEL ANALYSIS SKIPPED\n";
        std::cout << "=============================\n";
        std::cout << "🚫 " << vpnStatus.errorMessage << "\n";
        std::cout << "🔧 Unable to validate which changes are uncommitted locally\n";
        std::cout << "💡 SOLUTION: Connect to VPN for full analysis\n";
        if (!vpnStatus.remoteUrl.empty()) {
            std::cout << "📡 Remote URL: " << vpnStatus.remoteUrl << "\n";
        }
        std::cout << "\n";
        std::cout << "📊 SUMMARY: 0 files analyzed (remote validation required)\n";
        std::cout << "🔍 NOTE: Personal analysis will still run with available files\n";
        
        // Still return file list for personal analysis (which doesn't need remote access)
        std::vector<ChangeAnalysis> quickResults;
        for (const auto& file : changedFiles) {
            ChangeAnalysis analysis;
            analysis.filepath = file;
            analysis.source = UNKNOWN_CHANGE;
            analysis.confidence = 0.0; // Low confidence due to no remote validation
            analysis.ownerInfo = "UNKNOWN_NO_REMOTE";
            analysis.modifyingProcess = "NO_ANALYSIS";
            quickResults.push_back(analysis);
        }
        return quickResults;
    }

    if (!quietMode) {
        std::cout << "\nStarting analysis...\n";
        std::cout << "╔════════════════════════════════════════════════════════════╗\n";
        std::cout << "║ This process analyzes file ownership and process activity  ║\n";  
        std::cout << "║ Each file may take several seconds to process completely   ║\n";
        std::cout << "╚════════════════════════════════════════════════════════════╝\n\n";
    } else {
        std::cout << "Analyzing " << changedFiles.size() << " changed file(s)...\n";
    }
    
    for (size_t i = 0; i < changedFiles.size(); i++) {
        const auto& file = changedFiles[i];
        
        // Check if we should analyze this file in detail
        bool shouldAnalyze = shouldAnalyzeFile(file);
        
        if (!quietMode && shouldAnalyze) {
            // Show progress for meaningful files only
            double progress = ((double)(i + 1) / changedFiles.size()) * 100.0;
            std::cout << "📁 [" << (i + 1) << "/" << changedFiles.size() << "] ";
            std::cout << "(" << std::fixed << std::setprecision(1) << progress << "%) ";
            std::cout << "Analyzing: " << file << "..." << std::endl;
        } else if (!quietMode && !shouldAnalyze) {
            // Just show progress for system files, no detailed analysis
            double progress = ((double)(i + 1) / changedFiles.size()) * 100.0;
            std::cout << "⏭️  [" << (i + 1) << "/" << changedFiles.size() << "] ";
            std::cout << "(" << std::fixed << std::setprecision(1) << progress << "%) ";
            std::cout << "Skipping: " << file << " (system file)" << std::endl;
        }
        
        auto start = std::chrono::high_resolution_clock::now();
        
        if (shouldAnalyze) {
            results.push_back(analyzeFileChange(file, !quietMode)); // Full analysis for meaningful files
        } else {
            // Quick analysis for system files
            ChangeAnalysis quickAnalysis;
            quickAnalysis.filepath = file;
            quickAnalysis.source = UNKNOWN_CHANGE;
            quickAnalysis.confidence = 0.1;
            quickAnalysis.ownerInfo = "SYSTEM_FILE";
            results.push_back(quickAnalysis);
        }
        
        auto end = std::chrono::high_resolution_clock::now();
        
        if (!quietMode && shouldAnalyze) {
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
            std::cout << " ✅ Done (" << duration.count() << "ms)" << std::endl;
        }
    }
    
    if (!quietMode) {
        std::cout << "\n🎉 Analysis completed! Processed " << changedFiles.size() << " file(s).\n";
    }
    
    // Analyze timestamp patterns to refine confidence
    adjustConfidenceByTimestamp(results);
    
    return results;
}

void OSLevelChangeDetector::displayResults(const std::vector<ChangeAnalysis>& results) {
    std::cout << "\n=== OS-LEVEL CHANGE ANALYSIS SUMMARY ===\n";
    
    // Group by change source and owner
    std::map<std::string, std::vector<std::string>> userChanges;
    std::map<std::string, std::vector<std::string>> konyChanges;
    std::map<std::string, std::vector<std::string>> systemChanges;
    std::map<std::string, std::vector<std::string>> unknownChanges;
    
    int totalFiles = results.size();
    int highConfidenceFiles = 0;
    
    for (const auto& analysis : results) {
            if (analysis.filepath == "nul") continue; // Never process 'nul' for deletion or erasure
        std::string key = analysis.ownerInfo + " (" + analysis.modifyingProcess + ")";
        
        if (analysis.confidence >= 0.7) {
            highConfidenceFiles++;
        }
        
        switch (analysis.source) {
            case USER_CHANGE:
                userChanges[key].push_back(analysis.filepath);
                break;
            case KONY_CHANGE:
                konyChanges[key].push_back(analysis.filepath);
                break;
            case SYSTEM_CHANGE:
                systemChanges[key].push_back(analysis.filepath);
                break;
            default:
                unknownChanges[key].push_back(analysis.filepath);
                break;
        }
    }
    
    std::cout << "\n📊 OVERVIEW:\n";
    std::cout << "   Total files analyzed: " << totalFiles << "\n";
    std::cout << "   High confidence (>=70%): " << highConfidenceFiles << "\n\n";
    
    // Display USER CHANGES
    if (!userChanges.empty()) {
        std::cout << "👤 USER CHANGES:\n";
        for (const auto& [owner, files] : userChanges) {
            std::cout << "   " << owner << ": " << files.size() << " file(s)\n";
            if (files.size() <= 5) {
                for (const auto& file : files) {
                    std::cout << "     • " << file << "\n";
                }
            } else {
                for (int i = 0; i < 3; ++i) {
                    std::cout << "     • " << files[i] << "\n";
                }
                std::cout << "     • ... and " << (files.size() - 3) << " more files\n";
            }
        }
        std::cout << "\n";
    }
    
    // Display KONY CHANGES
    if (!konyChanges.empty()) {
        std::cout << "🔧 KONY IDE CHANGES:\n";
        for (const auto& [owner, files] : konyChanges) {
            std::cout << "   " << owner << ": " << files.size() << " file(s)\n";
        }
        std::cout << "\n";
    }
    
    // Display UNKNOWN CHANGES (most common)
    if (!unknownChanges.empty()) {
        std::cout << "❓ UNKNOWN SOURCE CHANGES:\n";
        for (const auto& [owner, files] : unknownChanges) {
            std::cout << "   " << owner << ": " << files.size() << " file(s)\n";
        }
        std::cout << "\n";
    }
    
    // Display SYSTEM CHANGES
    if (!systemChanges.empty()) {
        std::cout << "⚙️  SYSTEM CHANGES:\n";
        for (const auto& [owner, files] : systemChanges) {
            std::cout << "   " << owner << ": " << files.size() << " file(s)\n";
        }
        std::cout << "\n";
    }
    
    std::cout << "💡 INTERPRETATION:\n";
    std::cout << "   👤 USER CHANGES = Files you manually edited\n";
    std::cout << "   🔧 KONY IDE = Files modified by Kony Visualizer\n";
    std::cout << "   ❓ UNKNOWN = Cannot determine source (likely line ending issues)\n";
    std::cout << "   ⚙️  SYSTEM = System/background processes\n\n";
}

std::vector<std::string> OSLevelChangeDetector::getGitChangedFiles(int maxFiles, const std::string& repositoryPath) {
    FastGitStatusReader::GitStatusOptions options;
    options.maxFiles = maxFiles;
    options.includeUntracked = true;
    options.timeout = std::chrono::milliseconds(15000);
    options.repositoryPath = repositoryPath;
    
    auto allFiles = FastGitStatusReader::getChangedFiles(options);
    
    // PRECISE FILTERING: Only keep files with YOUR manual code changes
    std::vector<std::string> filteredFiles;
    int skippedCount = 0;
    
        for (const auto& file : allFiles) {
            if (isFilteredFile(file)) {
                skippedCount++;
                continue;
            }
            filteredFiles.push_back(file);
        }
    
    std::cout << "🎯 PRECISE FILTERING: " << allFiles.size() << " files → " 
              << filteredFiles.size() << " YOUR manual changes" << std::endl;
    std::cout << "   🚫 Skipped " << skippedCount << " Kony auto-generated files" << std::endl;
    
    // Show exactly what we'll analyze
    if (!filteredFiles.empty()) {
        std::cout << "\n📝 ANALYZING YOUR CHANGES:" << std::endl;
        for (const auto& file : filteredFiles) {
            // Final safeguard: skip 'nul' from output and erase list
            if (file == "nul") continue;
            // Remove status prefix if present
            std::string displayFile = file;
            if (file.find("UU ") == 0 || file.find("M ") == 0) {
                displayFile = file.substr(3); // Remove "UU " or "M " prefix
            }
            std::cout << "   • " << displayFile << std::endl;
        }
    }
    
    return filteredFiles;
}

bool OSLevelChangeDetector::isUserEditingProcess(const std::string& processName) {
    if (processName.empty()) return false;
    
    std::string lowerName = processName;
    std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);
    
    // Text editors and user editing tools
    std::vector<std::string> userEditors = {
        "notepad++.exe", "notepad.exe", "sublime_text.exe", "atom.exe",
        "vim.exe", "emacs.exe", "nano.exe", "gedit.exe", "kate.exe",
        "textmate.exe", "brackets.exe", "ultraedit.exe", "editplus.exe"
    };
    
    for (const auto& editor : userEditors) {
        if (lowerName.find(editor) != std::string::npos) {
            return true;
        }
    }
    
    return false;
}

bool OSLevelChangeDetector::isDevelopmentToolProcess(const std::string& processName) {
    if (processName.empty()) return false;
    
    std::string lowerName = processName;
    std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);
    
    // Development tools and IDEs
    std::vector<std::string> devTools = {
        "code.exe", "devenv.exe", "eclipse.exe", "intellij", "studio",
        "visualstudio", "webstorm", "phpstorm", "pycharm", "rubymine",
        "clion", "appcode", "datagrip", "rider", "goland", "netbeans"
    };
    
    for (const auto& tool : devTools) {
        if (lowerName.find(tool) != std::string::npos) {
            return true;
        }
    }
    
    return false;
}

void OSLevelChangeDetector::adjustConfidenceByFilePattern(ChangeAnalysis& analysis) {
    std::string filepath = analysis.filepath;
    std::transform(filepath.begin(), filepath.end(), filepath.begin(), ::tolower);
    
    // Patterns that indicate Kony-generated files (reduce confidence for USER_CHANGE)
    std::vector<std::string> konyGeneratedPatterns = {
        "controlleractions.js",  // Kony controller action files
        ".webmeta/",            // Kony metadata
        "studioactions/",       // Kony studio actions
        "/modules/require/",    // Kony module files
        "headlessbuild.properties" // Kony build properties
    };
    
    // Patterns that indicate user-edited files (increase confidence for USER_CHANGE)
    std::vector<std::string> userEditedPatterns = {
        ".md", ".txt", ".json", ".xml", ".yaml", ".yml", 
        ".css", ".scss", ".less", ".html", ".htm"
    };
    
    bool isLikelyKonyGenerated = false;
    bool isLikelyUserEdited = false;
    
    for (const auto& pattern : konyGeneratedPatterns) {
        if (filepath.find(pattern) != std::string::npos) {
            isLikelyKonyGenerated = true;
            break;
        }
    }
    
    for (const auto& pattern : userEditedPatterns) {
        if (filepath.find(pattern) != std::string::npos) {
            isLikelyUserEdited = true;
            break;
        }
    }
    
    // Adjust confidence based on file patterns
    if (analysis.source == USER_CHANGE && isLikelyKonyGenerated) {
        // User change classification but file looks Kony-generated - reduce confidence
        analysis.confidence *= 0.4;
        // If confidence drops too low, reclassify as KONY_CHANGE
        if (analysis.confidence < 0.5) {
            analysis.source = KONY_CHANGE;
            analysis.confidence = 0.8;
        }
    } else if (analysis.source == USER_CHANGE && isLikelyUserEdited) {
        // User change and file looks user-edited - increase confidence
        analysis.confidence = std::min(0.98, analysis.confidence * 1.1);
    } else if (analysis.source == KONY_CHANGE && isLikelyUserEdited && isUserEditingProcess(analysis.modifyingProcess)) {
        // Kony classification but edited with text editor and looks user-editable - reclassify
        analysis.source = USER_CHANGE;
        analysis.confidence = 0.85;
    }
}

void OSLevelChangeDetector::adjustConfidenceByTimestamp(std::vector<ChangeAnalysis>& results) {
    if (results.empty()) return;
    
    // Convert FILETIME to time_t for easier comparison
    auto convertFileTime = [](FILETIME ft) -> std::chrono::system_clock::time_point {
        ULARGE_INTEGER ull;
        ull.LowPart = ft.dwLowDateTime;
        ull.HighPart = ft.dwHighDateTime;
        
        // Convert Windows FILETIME (100ns intervals since 1601) to Unix time
        uint64_t windowsEpoch = 116444736000000000ULL; // 1601 to 1970 in 100ns intervals
        uint64_t unixTime = (ull.QuadPart - windowsEpoch) / 10000000ULL; // Convert to seconds
        
        return std::chrono::system_clock::from_time_t(static_cast<time_t>(unixTime));
    };
    
    // Get file modification times for analysis
    struct FileTimeInfo {
        size_t index;
        std::chrono::system_clock::time_point modTime;
        bool isKonyPattern;
    };
    
    std::vector<FileTimeInfo> fileTimes;
    for (size_t i = 0; i < results.size(); i++) {
        // We need to get the file modification time - let's add it to FileOwnershipInfo
        WIN32_FIND_DATAA findData;
        HANDLE hFind = FindFirstFileA(results[i].filepath.c_str(), &findData);
        if (hFind != INVALID_HANDLE_VALUE) {
            FileTimeInfo info;
            info.index = i;
            info.modTime = convertFileTime(findData.ftLastWriteTime);
            
            // Check if this looks like a Kony-generated file pattern
            std::string filepath = results[i].filepath;
            std::transform(filepath.begin(), filepath.end(), filepath.begin(), ::tolower);
            info.isKonyPattern = (filepath.find("controlleractions.js") != std::string::npos ||
                                filepath.find(".webmeta/") != std::string::npos ||
                                filepath.find("studioactions/") != std::string::npos ||
                                filepath.find("/modules/require/") != std::string::npos);
            
            fileTimes.push_back(info);
            FindClose(hFind);
        }
    }
    
    if (fileTimes.empty()) return;
    
    // Sort by modification time
    std::sort(fileTimes.begin(), fileTimes.end(), 
              [](const FileTimeInfo& a, const FileTimeInfo& b) {
                  return a.modTime < b.modTime;
              });
    
    // Look for burst patterns (many files modified within a short time window)
    const auto BURST_WINDOW = std::chrono::minutes(5); // 5-minute window
    const size_t MIN_BURST_SIZE = 5; // At least 5 files to consider a burst
    
    for (size_t i = 0; i < fileTimes.size(); ) {
        size_t burstStart = i;
        auto burstStartTime = fileTimes[i].modTime;
        
        // Find all files modified within the burst window
        while (i < fileTimes.size() && 
               (fileTimes[i].modTime - burstStartTime) <= BURST_WINDOW) {
            i++;
        }
        
        size_t burstSize = i - burstStart;
        
        // If we found a burst, adjust confidence
        if (burstSize >= MIN_BURST_SIZE) {
            // Count how many files in the burst have Kony patterns
            size_t konyPatternCount = 0;
            for (size_t j = burstStart; j < i; j++) {
                if (fileTimes[j].isKonyPattern) {
                    konyPatternCount++;
                }
            }
            
            // If most files in the burst have Kony patterns, it's likely a tool-generated burst
            double konyRatio = static_cast<double>(konyPatternCount) / burstSize;
            
            if (konyRatio > 0.7) { // More than 70% are Kony patterns
                // This looks like a tool-generated burst - reduce USER_CHANGE confidence
                for (size_t j = burstStart; j < i; j++) {
                    size_t resultIndex = fileTimes[j].index;
                    if (results[resultIndex].source == USER_CHANGE) {
                        results[resultIndex].confidence *= 0.3; // Significantly reduce confidence
                        
                        // If confidence drops too low, reclassify as KONY_CHANGE
                        if (results[resultIndex].confidence < 0.5) {
                            results[resultIndex].source = KONY_CHANGE;
                            results[resultIndex].confidence = 0.85;
                        }
                    }
                }
            }
        }
    }
}

bool OSLevelChangeDetector::shouldAnalyzeFile(const std::string& filepath) {
    std::string filename = filepath;
    std::transform(filename.begin(), filename.end(), filename.begin(), ::tolower);
    
    // Skip system/temporary files
    if (filename.find("temp_") != std::string::npos ||
        filename.find(".meta-info") != std::string::npos ||
        filename.find("headlessbuild.properties") != std::string::npos ||
        filename.find("localfiles.meta") != std::string::npos ||
        filename == "nul" ||
        filename.find(".tmp") != std::string::npos ||
        filename.find("git_") != std::string::npos ||
        filename.find("branch_") != std::string::npos) {
        return false;
    }
    
    // ONLY analyze files that have LOCAL uncommitted changes (YOUR changes)
    if (!hasUncommittedLocalChanges(filepath)) {
        return false; // Skip files already committed remotely
    }
    
    // Only analyze meaningful code files
    if (filename.find(".js") != std::string::npos ||
        filename.find(".java") != std::string::npos ||
        filename.find(".xml") != std::string::npos ||
        filename.find(".json") != std::string::npos ||
        filename.find(".properties") != std::string::npos ||
        filename.find("controller") != std::string::npos ||
        filename.find("module") != std::string::npos) {
        return true;
    }
    
    return false;
}

bool OSLevelChangeDetector::hasUncommittedLocalChanges(const std::string& filepath) {
    // Check if file has uncommitted changes (modified, staged, or untracked)
    std::string tempFile = getTempFilePath("local_changes_" + std::to_string(GetCurrentProcessId()) + ".tmp");
    
    // Check if file is modified (unstaged)
    std::string command = "git status --porcelain \"" + filepath + "\" > \"" + tempFile + "\" 2>nul";
    int result = std::system(command.c_str());
    
    bool hasChanges = false;
    
    // Read result - if file appears in git status --porcelain, it has local changes
    std::ifstream file(tempFile);
    std::string line;
    if (file.is_open()) {
        if (std::getline(file, line) && !line.empty()) {
            // Check status codes: M (modified), A (added), D (deleted), R (renamed), etc.
            if (line.length() >= 2) {
                char status1 = line[0]; // Index status
                char status2 = line[1]; // Working tree status
                
                // If either position shows a change, this file has uncommitted changes
                if (status1 != ' ' || status2 != ' ') {
                    hasChanges = true;
                }
            }
        }
        file.close();
    }
    
    // Remove temp file immediately after use
    std::remove(tempFile.c_str());
    
    return hasChanges;
}

// Git cleanup methods implementation
bool OSLevelChangeDetector::discardAllChanges(const std::string& repositoryPath, bool quietMode) {
    if (!quietMode) {
        std::cout << "🗑️  Discarding all unstaged changes...\n";
    }
    
    std::string command = "git checkout -- .";
    if (!repositoryPath.empty()) {
        command = "git -C \"" + repositoryPath + "\" checkout -- .";
    }
    
    if (!quietMode) {
        std::cout << "   Executing: " << command << std::endl;
    }
    
    int result = std::system(command.c_str());
    bool success = (result == 0);
    
    if (!quietMode) {
        if (success) {
            std::cout << "   ✅ Modified files reverted to last commit state\n";
        } else {
            std::cout << "   ❌ Failed to discard changes (exit code: " << result << ")\n";
        }
    }
    
    return success;
}

bool OSLevelChangeDetector::removeUntrackedFiles(const std::string& repositoryPath, bool quietMode) {
    if (!quietMode) {
        std::cout << "🧹 Removing untracked files and directories...\n";
    }
    
    std::string command = "git clean -fd";
    if (!repositoryPath.empty()) {
        command = "git -C \"" + repositoryPath + "\" clean -fd";
    }
    
    if (!quietMode) {
        std::cout << "   Executing: " << command << std::endl;
    }
    
    int result = std::system(command.c_str());
    bool success = (result == 0);
    
    if (!quietMode) {
        if (success) {
            std::cout << "   ✅ Untracked files and directories removed\n";
        } else {
            std::cout << "   ❌ Failed to remove untracked files (exit code: " << result << ")\n";
        }
    }
    
    return success;
}

bool OSLevelChangeDetector::performFullCleanup(const std::string& repositoryPath, bool quietMode) {
    if (!quietMode) {
        std::cout << "\n🚿 PERFORMING FULL GIT CLEANUP\n";
        std::cout << "==============================\n";
    }
    
    // Get lists of files that will be affected before cleanup
    auto modifiedFiles = getModifiedFiles(repositoryPath);
    auto untrackedFiles = getUntrackedFiles(repositoryPath);
    // Remove 'nul' from both lists
    modifiedFiles.erase(std::remove(modifiedFiles.begin(), modifiedFiles.end(), "nul"), modifiedFiles.end());
    untrackedFiles.erase(std::remove(untrackedFiles.begin(), untrackedFiles.end(), "nul"), untrackedFiles.end());
    
    if (!quietMode) {
        if (!modifiedFiles.empty()) {
            std::cout << "\n📝 Modified files to be reverted (" << modifiedFiles.size() << "):\n";
            for (const auto& file : modifiedFiles) {
                std::cout << "   • " << file << "\n";
            }
        }
    // Perform cleanup operations
    bool discardSuccess = discardAllChanges(repositoryPath, quietMode);
    bool cleanSuccess = removeUntrackedFiles(repositoryPath, quietMode);
    bool overallSuccess = discardSuccess && cleanSuccess;

    if (!quietMode) {
        std::cout << "\n📊 CLEANUP SUMMARY:\n";
        std::cout << "   Modified files: " << (discardSuccess ? "✅ Reverted" : "❌ Failed") << " (" << modifiedFiles.size() << " files)\n";
        std::cout << "   Untracked files: " << (cleanSuccess ? "✅ Removed" : "❌ Failed") << " (" << untrackedFiles.size() << " files)\n";
        std::cout << "   Overall result: " << (overallSuccess ? "✅ SUCCESS" : "❌ PARTIAL/FAILED") << "\n";
    }

    return overallSuccess;
}
}

std::vector<std::string> OSLevelChangeDetector::getModifiedFiles(const std::string& repositoryPath) {
    std::vector<std::string> modifiedFiles;
    std::string tempFile = getTempFilePath("modified_files_" + std::to_string(GetCurrentProcessId()) + ".tmp");
    
    std::string command = "git status --porcelain";
    if (!repositoryPath.empty()) {
        command = "git -C \"" + repositoryPath + "\" status --porcelain";
    }
    command += " | findstr /R \"^.M \" > \"" + tempFile + "\" 2>nul";
    
    std::system(command.c_str());
    
    std::ifstream file(tempFile);
    std::string line;
    while (std::getline(file, line)) {
        if (line.length() >= 3) {
            // Remove the status prefix (e.g., " M ")
            std::string filename = line.substr(3);
            modifiedFiles.push_back(filename);
        }
    }
    file.close();
    
    // Remove temp file immediately after use
    std::remove(tempFile.c_str());
    
    return modifiedFiles;
}

std::vector<std::string> OSLevelChangeDetector::getUntrackedFiles(const std::string& repositoryPath) {
    std::vector<std::string> untrackedFiles;
    std::string tempFile = getTempFilePath("untracked_files_" + std::to_string(GetCurrentProcessId()) + ".tmp");
    
    std::string command = "git status --porcelain";
    if (!repositoryPath.empty()) {
        command = "git -C \"" + repositoryPath + "\" status --porcelain";
    }
    command += " | findstr /R \"^??\" > \"" + tempFile + "\" 2>nul";
    
    std::system(command.c_str());
    
    std::ifstream file(tempFile);
    std::string line;
    while (std::getline(file, line)) {
        if (line.length() >= 3) {
            // Remove the status prefix (e.g., "?? ")
            std::string filename = line.substr(3);
            untrackedFiles.push_back(filename);
        }
    }
    file.close();
    
    // Remove temp file immediately after use
    std::remove(tempFile.c_str());
    
    return untrackedFiles;
}

