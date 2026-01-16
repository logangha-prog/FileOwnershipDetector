#include "OSLevelChangeDetector.h"
#include "PersonalChangeFilter.h"
#include "VPNUtils.h"
#include <vector>
#include <string>
#include <algorithm>
#include <iostream>
#include <fstream>
#include <sys/stat.h>

// Forward declarations for missing functions
bool setCurrentDirectory(const std::string& path);
std::string getCurrentDirectory();
bool isGitRepository(const std::string& path);
void showUsage(const std::string& exeName);


bool executeGitCommand(const std::string& command) {
    std::cout << "Executing: " << command << std::endl;
    int result = std::system(command.c_str());
    return result == 0;

}

std::string getCurrentBranch(const std::string& repoPath = "") {
    // Use a unique temporary file to avoid conflicts
    std::string tempFile = "branch_" + std::to_string(GetCurrentProcessId()) + ".tmp";
    std::string command;
    
    if (!repoPath.empty()) {
        // Use git -C to specify repository path
        command = "git -C \"" + repoPath + "\" branch --show-current > " + tempFile + " 2>nul";
    } else {
        command = "git branch --show-current > " + tempFile + " 2>nul";
    }
    
    int result = std::system(command.c_str());
    if (result != 0) {
        std::remove(tempFile.c_str());
        return "";
    }
    // Read the result from temp file
    std::ifstream file(tempFile);
    std::string branchName;
    if (file.is_open()) {
        std::getline(file, branchName);
        file.close();
    }
    // Clean up temp file immediately
    std::remove(tempFile.c_str());
    // Remove trailing whitespace
    while (!branchName.empty() && (branchName.back() == '\n' || branchName.back() == '\r' || branchName.back() == ' ')) {
        branchName.pop_back();
    }
    return branchName;
}

void restoreOriginalDirectory(const std::string& originalDir, const std::string& repoPath) {
    if (!repoPath.empty() && originalDir != repoPath) {
        if (!setCurrentDirectory(originalDir)) {
            std::cerr << "Warning: Failed to restore original directory: " << originalDir << "\n";
        }
    }
}

int main(int argc, char* argv[]) {
    // Parse command line arguments
    bool performCommit = false;
    bool autoCommit = false;
    bool cleanupManualOnly = false;
    bool previewCleanup = false;
    bool localCompare = false;
    double confidenceThreshold = 0.7;
    std::string repositoryPath;
    std::string requiredBranch;
    bool quietMode = false;
    int fileLimit = 500;
    
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "--help" || arg == "-h") {
            showUsage(argv[0]);
            return 0;
        }
        else if (arg == "--commit" || arg == "-c") {
            performCommit = true;
        }
        else if (arg == "--auto-commit" || arg == "-ac") {
            performCommit = true;
            autoCommit = true;
        }
        else if (arg == "--cleanup-manual") {
            cleanupManualOnly = true;
        }
        else if (arg == "--preview-cleanup") {
            previewCleanup = true;
        }
        else if (arg == "--local-compare") {
            localCompare = true;
        }
        else if (arg == "--confidence") {
            if (i + 1 < argc) {
                confidenceThreshold = std::stod(argv[++i]);
                if (confidenceThreshold < 0.0 || confidenceThreshold > 1.0) {
                    std::cerr << "Error: Confidence threshold must be between 0.0 and 1.0\n";
                    return 1;
                }
            } else {
                std::cerr << "Error: --confidence requires a value\n";
                return 1;
            }
        }
        else if (arg == "--repo") {
            if (i + 1 < argc) {
                repositoryPath = argv[++i];
            } else {
                std::cerr << "Error: --repo requires a path\n";
                return 1;
            }
        }
        else if (arg == "--branch") {
            if (i + 1 < argc) {
                requiredBranch = argv[++i];
            } else {
                std::cerr << "Error: --branch requires a branch name\n";
                return 1;
            }
        }
        else if (arg == "--quiet" || arg == "-q") {
            quietMode = true;
        }
        else if (arg == "--limit") {
            if (i + 1 < argc) {
                fileLimit = std::stoi(argv[++i]);
                if (fileLimit <= 0) {
                    std::cerr << "Error: File limit must be greater than 0\n";
                    return 1;
                }
            } else {
                std::cerr << "Error: --limit requires a number\n";
                return 1;
            }
        }
        else if (arg.length() > 0 && arg[0] == '-') {
            std::cerr << "Error: Unknown option '" << arg << "'\n";
            std::cerr << "Use --help for usage information\n";
            return 1;
        }
        else {
            // Treat as repository path if no --repo was specified
            if (repositoryPath.empty()) {
                repositoryPath = arg;
            } else {
                std::cerr << "Error: Multiple repository paths specified\n";
                return 1;
            }
        }
    }
    
    // Handle repository path and directory changes
    std::string originalDirectory = getCurrentDirectory();
    std::string workingDirectory = repositoryPath.empty() ? originalDirectory : repositoryPath;
    
    // Validate and change to repository directory
    if (!repositoryPath.empty()) {
        struct stat buffer;
        if (stat(repositoryPath.c_str(), &buffer) != 0) {
            std::cerr << "Error: Repository path does not exist: " << repositoryPath << "\n";
            return 1;
        }
        
        if (!(buffer.st_mode & S_IFDIR)) {
            std::cerr << "Error: Repository path is not a directory: " << repositoryPath << "\n";
            return 1;
        }
        
        if (!setCurrentDirectory(repositoryPath)) {
            std::cerr << "Error: Failed to change to repository directory: " << repositoryPath << "\n";
            return 1;
        }
        
        workingDirectory = repositoryPath;
    }
    
    // Verify we're in a Git repository
    if (!isGitRepository(workingDirectory)) {
        std::cerr << "Error: Not a Git repository: " << workingDirectory << "\n";
        std::cerr << "Please run this tool from within a Git repository or specify a valid Git repository path.\n";
        
        // Restore original directory
        if (!repositoryPath.empty()) {
            setCurrentDirectory(originalDirectory);
        }
        return 1;
    }
    
    OSLevelChangeDetector detector;
    
    std::cout << "Windows API File Ownership & Process Detection Tool\n";
    std::cout << "==================================================\n";
    std::cout << "Repository: " << workingDirectory << "\n";
    std::cout << "Mode: " << (performCommit ? (autoCommit ? "AUTO-COMMIT" : "COMMIT") : "DRY-RUN") << "\n";
    std::cout << "Local compare: " << (localCompare ? "ENABLED" : "DISABLED") << "\n";
    std::cout << "Confidence threshold: " << (confidenceThreshold * 100) << "%\n";
    if (!requiredBranch.empty()) {
        std::cout << "Required branch: " << requiredBranch << "\n";
    }
    std::cout << "\n";
    
    // Get current branch for validation
    std::string currentBranch = getCurrentBranch(workingDirectory);
    std::cout << "Current branch: " << currentBranch << std::endl;
    
    // Check if on protected branches without specific branch requirement
    bool isOnProtectedBranch = (currentBranch == "develop-sigma" || 
                               currentBranch == "develop");
    
    if (requiredBranch.empty() && isOnProtectedBranch) {
        std::cout << "\n🛑 PROTECTED BRANCH DETECTED!" << std::endl;
        std::cout << "======================================" << std::endl;
        std::cout << "You are on a protected branch: '" << currentBranch << "'" << std::endl;
        std::cout << "No specific branch was provided with --branch parameter." << std::endl;
        std::cout << "\n🗑️  DISCARDING ALL UNSTAGED CHANGES..." << std::endl;
        
        // Discard all unstaged changes
        std::cout << "   Executing: git checkout -- ." << std::endl;
        int discardResult = std::system("git checkout -- .");
        
        std::cout << "   Executing: git clean -fd" << std::endl;
        int cleanResult = std::system("git clean -fd");
        
        if (discardResult == 0 && cleanResult == 0) {
            std::cout << "\n✅ All unstaged changes discarded successfully!" << std::endl;
            std::cout << "   Modified files: Reverted to last commit" << std::endl;
            std::cout << "   Untracked files: Removed" << std::endl;
        } else {
            std::cout << "\n⚠️  Warning: Some changes may not have been discarded." << std::endl;
        }
        
        std::cout << "\n💡 RECOMMENDATION:" << std::endl;
        std::cout << "   Create your personal branch: git checkout -b gabriel/your-feature-name" << std::endl;
        std::cout << "   Then use: --branch gabriel/your-feature-name for protected analysis" << std::endl;
        
        // Restore original directory
        if (!repositoryPath.empty()) {
            setCurrentDirectory(originalDirectory);
        }
        return 0;
    }
    
    // Check branch requirement if specified
    if (!requiredBranch.empty()) {
        std::cout << "Required branch: " << requiredBranch << std::endl;
        
        if (currentBranch != requiredBranch) {
            std::cout << "\n🛑 BRANCH MISMATCH!" << std::endl;
            std::cout << "=============================" << std::endl;
            std::cout << "You are on branch: '" << currentBranch << "'" << std::endl;
            std::cout << "Required branch: '" << requiredBranch << "'" << std::endl;
            std::cout << "\n💡 RECOMMENDATION:" << std::endl;
            std::cout << "   Switch to your branch first: git checkout " << requiredBranch << std::endl;
            std::cout << "   Or create it if it doesn't exist: git checkout -b " << requiredBranch << std::endl;
            std::cout << "\n🚫 Analysis skipped to prevent accidental commits to wrong branch." << std::endl;
            
            // Restore original directory
            if (!repositoryPath.empty()) {
                setCurrentDirectory(originalDirectory);
            }
            return 0;
        }
        
        std::cout << "✅ Branch verification passed!" << std::endl;
    }

    // Get UNCOMMITTED LOCAL CHANGES - SIMPLE GIT-BASED DETECTION
    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "🔍 Checking VPN connectivity..." << std::endl;

    bool vpnConnected = false;
    if (!localCompare) {
        std::string branchCountFile = "branch_count_" + std::to_string(GetCurrentProcessId()) + ".tmp";
        std::string branchCountCommand = "git -c http.sslVerify=false -C \"" + workingDirectory + "\" ls-remote --heads https://lnxocpgit1.dev.ocp.banorte.com:1443/elina/elina.git | find /c /v \"\" > " + branchCountFile + " 2>&1";
        std::system(branchCountCommand.c_str());
        std::cout << "🔍 Command executed: " << branchCountCommand << std::endl;

        std::ifstream countStream(branchCountFile);
        std::string countStr;
        if (std::getline(countStream, countStr)) {
            try {
                int branchCount = std::stoi(countStr);
                vpnConnected = (branchCount > 0);
                std::cout << "   Found " << branchCount << " remote branches" << std::endl;
            } catch (...) {
                vpnConnected = false;
            }
        }
        countStream.close();
        std::remove(branchCountFile.c_str());
    } else {
        vpnConnected = false; // Force local comparison mode
        std::cout << "   Local compare mode enabled: Skipping VPN check and remote branch analysis." << std::endl;
    }

    std::cout << "   VPN Connected: " << (vpnConnected ? "YES" : "NO") << std::endl;

    // Get all uncommitted files using your existing function
    std::vector<std::string> uncommittedFiles = detector.getGitChangedFiles(fileLimit, workingDirectory);

    std::cout << "📊 Found " << uncommittedFiles.size() << " uncommitted files total" << std::endl;
    // If localCompare is enabled, force all comparisons to use local branches only
    if (localCompare || !vpnConnected) {
        if (!vpnConnected) {
            std::cout << "🚫 VPN DISCONNECTED: Analysis blocked for security" << std::endl;
            std::cout << "💡 Connect to VPN to verify which changes are really yours" << std::endl;
        } else {
            std::cout << "� Local compare mode enabled: All analysis will use local branches only." << std::endl;
        }
        std::cout << "�📋 Local changes detected: " << uncommittedFiles.size() << " files" << std::endl;
        
        // Handle preview mode - show what would be cleaned up
        if (previewCleanup) {
            std::cout << "\n🔍 CLEANUP PREVIEW (DRY-RUN MODE)" << std::endl;
            std::cout << "=================================" << std::endl;
            
            // Get all modified and untracked files
            auto allModified = detector.getModifiedFiles(workingDirectory);
            auto allUntracked = detector.getUntrackedFiles(workingDirectory);
            
            // Show what YOUR files are (would be preserved)
            std::cout << "\n✅ YOUR MANUAL FILES (would be preserved - " << uncommittedFiles.size() << " files):" << std::endl;
            for (const auto& file : uncommittedFiles) {
                std::cout << "   📝 " << file << std::endl;
            }
            
            // Calculate what would be discarded vs erased
            std::vector<std::string> toDiscard, toErase;
            
            // Modified files that are NOT in your manual list = would be DISCARDED
            for (const auto& file : allModified) {
                bool isYourFile = std::find(uncommittedFiles.begin(), uncommittedFiles.end(), file) != uncommittedFiles.end();
                if (!isYourFile) {
                    toDiscard.push_back(file);
                }
            }
            
            // Untracked files that are NOT in your manual list = would be ERASED
            for (const auto& file : allUntracked) {
                bool isYourFile = std::find(uncommittedFiles.begin(), uncommittedFiles.end(), file) != uncommittedFiles.end();
                if (!isYourFile && !isFilteredFile(file)) {
                    toErase.push_back(file);
                }
            }
            
            std::cout << "\n🗑️  FILES TO BE DISCARDED (reverted to last commit - " << toDiscard.size() << " files):" << std::endl;
            if (toDiscard.empty()) {
                std::cout << "   (None)" << std::endl;
            } else {
                for (const auto& file : toDiscard) {
                    std::cout << "   🔄 " << file << std::endl;
                }
            }
            
            std::cout << "\n🚮 FILES TO BE ERASED (permanently deleted - " << toErase.size() << " files):" << std::endl;
            if (toErase.empty()) {
                std::cout << "   (None)" << std::endl;
            } else {
                for (const auto& file : toErase) {
                    std::cout << "   🗑️  " << file << std::endl;
                }
            }
            
            std::cout << "\n📊 CLEANUP SUMMARY:" << std::endl;
            std::cout << "   ✅ Files to preserve: " << uncommittedFiles.size() << std::endl;
            std::cout << "   🔄 Files to discard: " << toDiscard.size() << std::endl;
            std::cout << "   🗑️  Files to erase: " << toErase.size() << std::endl;
            std::cout << "   📁 Total affected: " << (toDiscard.size() + toErase.size()) << std::endl;
            
            std::cout << "\n💡 To actually perform cleanup:" << std::endl;
            std::cout << "   Run with --cleanup-manual instead of --preview-cleanup" << std::endl;
            
            // Restore original directory
            if (!repositoryPath.empty()) {
                setCurrentDirectory(originalDirectory);
            }
            return 0;
        }
        
        // Handle cleanup-manual mode even without VPN
        if (cleanupManualOnly) {
            std::cout << "\n🧹 CLEANUP MODE: Preserving your manual changes" << std::endl;
            std::cout << "===========================================" << std::endl;
            
            // First, stash your manual changes to preserve them
            std::cout << "\n📦 Step 1: Stashing your manual changes..." << std::endl;
            std::string stashCommand = "git stash push -m \"Preserving manual changes before cleanup\"";
            for (const auto& file : uncommittedFiles) {
                stashCommand += " \"" + file + "\"";
            }
            std::cout << "   Executing: " << stashCommand << std::endl;
            int stashResult = std::system(stashCommand.c_str());
            
            if (stashResult == 0) {
                std::cout << "   ✅ Manual changes stashed successfully" << std::endl;
                
                // Now perform full cleanup
                std::cout << "\n🗑️  Step 2: Cleaning all remaining changes..." << std::endl;
                bool cleanupSuccess = detector.performFullCleanup(workingDirectory, quietMode);
                
                if (cleanupSuccess) {
                    // Restore your manual changes
                    std::cout << "\n📥 Step 3: Restoring your manual changes..." << std::endl;
                    std::cout << "   Executing: git stash pop" << std::endl;
                    int popResult = std::system("git stash pop");
                    
                    if (popResult == 0) {
                        std::cout << "   ✅ Manual changes restored successfully" << std::endl;
                        std::cout << "\n🎉 CLEANUP COMPLETE!" << std::endl;
                        std::cout << "   ✅ All auto-generated files discarded" << std::endl;
                        std::cout << "   ✅ Your " << uncommittedFiles.size() << " manual files preserved" << std::endl;
                    } else {
                        std::cout << "   ⚠️  Warning: Failed to restore stashed changes" << std::endl;
                        std::cout << "   💡 Run 'git stash pop' manually to restore your changes" << std::endl;
                    }
                } else {
                    std::cout << "\n❌ Cleanup failed. Your changes are still stashed." << std::endl;
                    std::cout << "💡 Run 'git stash pop' to restore your changes" << std::endl;
                }
            } else {
                std::cout << "   ❌ Failed to stash changes. Cleanup aborted for safety." << std::endl;
            }
            
            // Restore original directory
            if (!repositoryPath.empty()) {
                setCurrentDirectory(originalDirectory);
            }
            return 0;
        }
        
        return 0; // Normal VPN disconnected exit
    }

    // VPN is connected and localCompare is NOT enabled - proceed with remote analysis
    if (vpnConnected && !localCompare) {
        std::cout << "✅ VPN CONNECTED: Running verified analysis..." << std::endl;
    }

    // Initialize personal change filter with your identity  
    PersonalChangeFilter personalFilter("huertaga", "huertaga@globalhitss.com", workingDirectory);
    
    std::cout << "Analyzing file changes using OS-level information...\n";
    
    auto results = detector.analyzeAllGitChanges(quietMode, fileLimit, workingDirectory);
    detector.displayResults(results);
    
    // Collect all changed files for personal filtering
    std::vector<std::string> allFiles;
    for (const auto& result : results) {
        allFiles.push_back(result.filepath);
    }
    
    std::vector<std::string> yourChanges;
    std::vector<std::string> konyFiles;

    for (const auto& file : uncommittedFiles) {
        // Check if file exists in remote develop-sigma branch
        std::string remoteCheckFile = "remote_check_" + std::to_string(GetCurrentProcessId()) + ".tmp";
        std::string remoteCommand = "git -C \"" + workingDirectory + "\" ls-tree develop-sigma \"" + file + "\" > " + remoteCheckFile + " 2>&1";
        int remoteResult = std::system(remoteCommand.c_str());
        bool existsInRemote = (remoteResult == 0);
        // Check if file has actual content changes (not just metadata)
        std::string diffCheckFile = "diff_check_" + std::to_string(GetCurrentProcessId()) + ".tmp";
    std::string diffCommand = "git -C \"" + workingDirectory + "\" diff -- \"" + file + "\" | findstr /C:\"+\" /C:\"-\" > " + diffCheckFile + " 2>&1";
        std::system(diffCommand.c_str());
        std::ifstream diffStream(diffCheckFile);
        std::string diffLine;
        bool hasRealChanges = false;
        // Count actual content lines (not just Kony metadata)
        int contentChangeCount = 0;
        while (std::getline(diffStream, diffLine)) {
            if ((diffLine.find("+") == 0 || diffLine.find("-") == 0) && 
                diffLine.length() > 1) {
                std::string change = diffLine.substr(1);
                // Skip empty lines and Kony metadata patterns
                if (!change.empty() && 
                    change.find("kony") == std::string::npos &&
                    change.find("voltmx") == std::string::npos &&
                    change.find("webmeta") == std::string::npos) {
                    contentChangeCount++;
                }
            }
        }
        diffStream.close();
        hasRealChanges = (contentChangeCount > 0); // At least 3 real content changes
        // Clean up temp files immediately
        std::remove(remoteCheckFile.c_str());
        std::remove(diffCheckFile.c_str());
        
        // YOUR CHANGE = Not in remote + Has real content changes
        if (hasRealChanges) {
            yourChanges.push_back(file);
            if (!quietMode) {
                std::cout << "✅ YOUR CHANGE: " << file << " (" << contentChangeCount << " meaningful changes)" << std::endl;
            }            
        } else {
            konyFiles.push_back(file); // Everything else is Kony auto-generated
            if (!quietMode) {
                std::cout << "🚫 KONY FILE: " << file << " (no meaningful code changes)" << std::endl;
            }            
        }
    }

    // Display results
    std::cout << "\n🎯 YOUR ACTUAL CHANGES:" << std::endl;
    std::cout << "======================" << std::endl;

    if (!yourChanges.empty()) {
        std::cout << "\n✅ FILES YOU MODIFIED (" << yourChanges.size() << " files):" << std::endl;
        for (const auto& file : yourChanges) {
            std::cout << "   📝 " << file << std::endl;
        }
        std::cout << "\n💡 These files have YOUR meaningful content changes" << std::endl;
    } else {
        std::cout << "\n📭 No files with your actual modifications found" << std::endl;
    }

    if (!konyFiles.empty()) {
        std::cout << "\n🚫 KONY AUTO-FILES (" << konyFiles.size() << " files):" << std::endl;
        std::cout << "   These exist in remote or are metadata changes" << std::endl;
    }

    std::cout << "\n📈 SUMMARY:" << std::endl;
    std::cout << "   ✅ Your new changes: " << yourChanges.size() << " files" << std::endl;
    std::cout << "   🚫 Kony/modified files: " << konyFiles.size() << " files" << std::endl;
    
    // Collect USER_CHANGE files based on confidence threshold
    std::vector<std::string> userFiles;
    for (const auto& result : results) {
        if (result.source == OSLevelChangeDetector::USER_CHANGE && result.confidence > confidenceThreshold) {
            userFiles.push_back(result.filepath);
        }
    }

    // Centralized file filtering for all output lists
    auto filterFiles = [](std::vector<std::string>& files) {
        files.erase(std::remove_if(files.begin(), files.end(), isFilteredFile), files.end());
    };
    filterFiles(yourChanges);
    filterFiles(konyFiles);
    filterFiles(userFiles);
    
    if (!userFiles.empty()) {
        std::cout << "\nFound " << userFiles.size() << " user-modified file(s) meeting confidence threshold:\n";
        for (const auto& file : userFiles) {
            std::cout << "  - " << file << "\n";
        }
        
        if (performCommit) {
            bool shouldCommit = true;
            
            if (!autoCommit) {
                std::cout << "\nDo you want to commit these files? (y/N): ";
                std::string response;
                std::getline(std::cin, response);
                std::transform(response.begin(), response.end(), response.begin(), ::tolower);
                shouldCommit = (response == "y" || response == "yes");
            }
            
            if (shouldCommit) {
                std::cout << "\nCommitting files...\n";
                
                // Stage the files
                std::string addCommand = "git add";
                for (const auto& file : userFiles) {
                    addCommand += " \"" + file + "\"";
                }
                
                if (executeGitCommand(addCommand)) {
                    // Commit the files
                    std::string commitCommand = "git commit -m \"User-modified files detected by OS-level analysis\"";
                    if (executeGitCommand(commitCommand)) {
                        std::cout << "\n✅ Successfully committed " << userFiles.size() << " file(s)!\n";
                    } else {
                        std::cerr << "\n❌ Failed to commit files. Check git status.\n";
                        restoreOriginalDirectory(originalDirectory, repositoryPath);
                        return 1;
                    }
                } else {
                    std::cerr << "\n❌ Failed to stage files for commit.\n";
                    restoreOriginalDirectory(originalDirectory, repositoryPath);
                    return 1;
                }
            } else {
                std::cout << "\nCommit cancelled by user.\n";
            }
        } else {
            // Dry-run mode - show what would be committed
            std::cout << "\n[DRY-RUN] To commit these files, you could run:\n";
            std::cout << "git add";
            for (const auto& file : userFiles) {
                std::cout << " \"" << file << "\"";
            }
            std::cout << "\ngit commit -m \"User-modified files detected by OS-level analysis\"\n";
            std::cout << "\nOr run this program with --commit to actually perform the commit.\n";
        }
    } else {
        std::cout << "\nNo user-modified files found with sufficient confidence (>= " 
                  << (confidenceThreshold * 100) << "%).\n";
    }
    
    // Restore original directory if we changed it
    restoreOriginalDirectory(originalDirectory, repositoryPath);
    
    if (!performCommit || !autoCommit) {
        std::cout << "\nPress Enter to exit...";
        std::cin.get();
    }
    
    return 0;
}