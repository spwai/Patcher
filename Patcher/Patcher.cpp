#include "Patcher.hpp"
#include <iostream>
#include <filesystem>

Patcher::Patcher(const std::string& sigsPath, const std::string& exePath) 
    : signaturesPath(sigsPath), targetExePath(exePath) {
}

bool Patcher::LoadSignatures() {
    std::cout << "Loading signatures from: " << signaturesPath << std::endl;
    versionSignatures = Utils::ReadSignaturesFromJson(signaturesPath);
    
    if (versionSignatures.empty()) {
        std::cout << "No signatures loaded!" << std::endl;
        return false;
    }
    
    std::cout << "Loaded " << versionSignatures.size() << " version(s) with signatures" << std::endl;
    return true;
}

bool Patcher::CheckVersionCompatibility(const std::string& exeVersion) {
    std::string normVersion = Utils::NormalizeVersion(exeVersion);
    std::cout << "Target EXE version: " << exeVersion << std::endl;

    if (versionSignatures.find(normVersion) == versionSignatures.end()) {
        std::cout << "No signatures found for version: " << normVersion << std::endl;
        std::cout << "Available versions:" << std::endl;
        for (const auto& version : versionSignatures) {
            std::cout << "  - " << version.first << std::endl;
        }
        return false;
    }
    
    std::cout << "Version compatibility check passed!" << std::endl;
    return true;
}

bool Patcher::ApplyPatches() {
    std::string exeVersion = Utils::GetFileVersion(targetExePath);
    if (exeVersion.empty()) {
        std::cout << "Failed to get EXE version!" << std::endl;
        return false;
    }
    
    std::string normVersion = Utils::NormalizeVersion(exeVersion);
    if (!CheckVersionCompatibility(exeVersion)) {
        return false;
    }
    
    const auto& signatures = versionSignatures[normVersion];
    int signaturesFound = 0;
    int signaturesPatched = 0;
    
    std::cout << "Applying patches for version: " << normVersion << std::endl;
    std::cout << "Found " << signatures.signatures.size() << " signatures to process" << std::endl;

    if (!Utils::ProcessAllPatterns(targetExePath, signatures.signatures, signaturesFound, signaturesPatched)) {
        return false;
    }
    
    LogResults(signaturesFound, signaturesPatched);
    return signaturesPatched > 0;
}

void Patcher::LogResults(int signaturesFound, int signaturesPatched) {
    std::cout << "\n=== PATCHING RESULTS ===" << std::endl;
    std::cout << "Signatures found: " << signaturesFound << std::endl;
    std::cout << "Signatures patched: " << signaturesPatched << std::endl;
    std::cout << "=========================" << std::endl;
}

bool Patcher::Run() {
    std::cout << "=== Minecraft Patcher ===" << std::endl;
    std::cout << "Target EXE: " << targetExePath << std::endl;
    std::cout << "Signatures: " << signaturesPath << std::endl;
    std::cout << "=========================" << std::endl;

    if (!std::filesystem::exists(signaturesPath)) {
        std::cout << "Error: Signatures file not found: " << signaturesPath << std::endl;
        return false;
    }
    
    if (!std::filesystem::exists(targetExePath)) {
        std::cout << "Error: Target EXE not found: " << targetExePath << std::endl;
        return false;
    }

    if (!LoadSignatures()) {
        return false;
    }

    return ApplyPatches();
}

int main() {
    std::string signaturesPath = "Sigs.json";
    std::string targetExePath = "../Minecraft.Windows.exe";
    
    Patcher patcher(signaturesPath, targetExePath);
    
    bool success = patcher.Run();
    
    if (success) {
        std::cout << "\nPatching completed successfully!" << std::endl;
    } else {
        std::cout << "\nPatching failed!" << std::endl;
    }
    
    std::cout << "\nPress any key to exit..." << std::endl;
    system("pause >nul");
    
    return success ? 0 : 1;
}