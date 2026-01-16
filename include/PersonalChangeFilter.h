#ifndef PERSONAL_CHANGE_FILTER_H
#define PERSONAL_CHANGE_FILTER_H

#include <string>
#include <vector>

class PersonalChangeFilter {
public:
    struct FileChangeInfo {
        std::string filepath;
        bool isYourChange;
        std::string reason;
    };
    
    struct FilterResult {
        std::vector<FileChangeInfo> yourChanges;
        std::vector<FileChangeInfo> othersChanges;
    };
    
    PersonalChangeFilter(const std::string& yourName, const std::string& yourEmail = "", const std::string& repositoryPath = "");
    
    FilterResult filterPersonalChanges(const std::vector<std::string>& changedFiles, bool vpnConnected);
    void printFilterResults(const FilterResult& result, bool vpnConnected);
    
private:
    std::string yourName;
    std::string yourEmail;
    std::string repositoryPath;
    
    bool isKonyFile(const std::string& filepath);
    bool isUserSourceFile(const std::string& filepath);
    std::string getFileExtension(const std::string& filepath);
};

#endif // PERSONAL_CHANGE_FILTER_H