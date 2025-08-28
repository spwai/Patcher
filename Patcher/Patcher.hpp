#pragma once
#include "Utils.hpp"
#include <string>
#include <map>

class Patcher {
private:
    std::string signaturesPath;
    std::string targetExePath;
    std::map<std::string, VersionSignatures> versionSignatures;
    
    bool LoadSignatures();
    bool CheckVersionCompatibility(const std::string& exeVersion);
    bool ApplyPatches();
    void LogResults(int signaturesFound, int signaturesPatched);

public:
    Patcher(const std::string& sigsPath, const std::string& exePath);
    bool Run();
};