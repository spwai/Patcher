#include "Utils.hpp"
#include "include/json.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <Windows.h>
#include <iostream>

using json = nlohmann::json;

namespace Utils {

std::vector<uint8_t> HexStringToBytes(const std::string& hexString) {
    std::vector<uint8_t> bytes;
    std::string hex = hexString;
    hex.erase(std::remove_if(hex.begin(), hex.end(), ::isspace), hex.end());
    std::transform(hex.begin(), hex.end(), hex.begin(), ::toupper);
    
    for (size_t i = 0; i < hex.length(); i += 2) {
        if (i + 1 < hex.length()) {
            std::string byteString = hex.substr(i, 2);
            if (byteString == "??") {
                bytes.push_back(0x00);
            } else {
                try {
                    uint8_t byte = static_cast<uint8_t>(std::stoi(byteString, nullptr, 16));
                    bytes.push_back(byte);
                } catch (...) {
                    bytes.push_back(0x00);
                }
            }
        }
    }
    return bytes;
}

std::vector<uint8_t> CreatePatternFromHex(const std::string& hexPattern) {
    return HexStringToBytes(hexPattern);
}

bool PatternMatches(const std::vector<uint8_t>& data, const std::vector<uint8_t>& pattern, size_t offset) {
    if (offset + pattern.size() > data.size()) return false;
    for (size_t i = 0; i < pattern.size(); ++i)
        if (pattern[i] != 0x00 && pattern[i] != data[offset + i])
            return false;
    return true;
}

bool ProcessAllPatterns(const std::string& filePath, const std::vector<SignatureData>& signatures, int& totalFound, int& totalPatched) {
    totalFound = 0;
    totalPatched = 0;
    std::fstream file(filePath, std::ios::binary | std::ios::in | std::ios::out);
    if (!file.is_open()) return false;
    file.seekg(0, std::ios::end);
    size_t fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    std::vector<uint8_t> fileData(fileSize);
    file.read(reinterpret_cast<char*>(fileData.data()), fileSize);
    bool fileModified = false;
    for (const auto& sig : signatures) {
        std::vector<uint8_t> findBytes = CreatePatternFromHex(sig.findPattern);
        std::vector<uint8_t> replaceBytes = CreatePatternFromHex(sig.replacePattern);
        if (replaceBytes.size() < findBytes.size())
            replaceBytes.resize(findBytes.size(), 0x90);
        else if (replaceBytes.size() > findBytes.size())
            replaceBytes.resize(findBytes.size());
        for (size_t i = 0; i <= fileData.size() - findBytes.size(); ++i) {
            if (PatternMatches(fileData, findBytes, i)) {
                totalFound++;
                for (size_t j = 0; j < replaceBytes.size(); ++j)
                    fileData[i + j] = replaceBytes[j];
                totalPatched++;
                fileModified = true;
            }
        }
    }
    if (fileModified) {
        file.seekp(0, std::ios::beg);
        file.write(reinterpret_cast<const char*>(fileData.data()), fileData.size());
        file.flush();
        file.close();
    } else {
        file.close();
    }
    return true;
}

std::string GetFileVersion(const std::string& filePath) {
    DWORD dwHandle = 0;
    DWORD dwSize = GetFileVersionInfoSizeA(filePath.c_str(), &dwHandle);
    if (dwSize == 0) return "";
    std::vector<BYTE> versionInfo(dwSize);
    if (!GetFileVersionInfoA(filePath.c_str(), dwHandle, dwSize, versionInfo.data())) return "";
    UINT size = 0;
    LPBYTE lpBuffer = nullptr;
    if (!VerQueryValueA(versionInfo.data(), "\\", reinterpret_cast<VOID FAR* FAR*>(&lpBuffer), &size)) return "";
    VS_FIXEDFILEINFO* pFileInfo = reinterpret_cast<VS_FIXEDFILEINFO*>(lpBuffer);
    DWORD major = (pFileInfo->dwFileVersionMS >> 16) & 0xffff;
    DWORD minor = (pFileInfo->dwFileVersionMS >> 0) & 0xffff;
    DWORD build = (pFileInfo->dwFileVersionLS >> 16) & 0xffff;
    DWORD revision = (pFileInfo->dwFileVersionLS >> 0) & 0xffff;
    std::ostringstream ss;
    ss << major << "." << minor << "." << build << "." << revision;
    return ss.str();
}

std::map<std::string, VersionSignatures> ReadSignaturesFromJson(const std::string& jsonPath) {
    std::map<std::string, VersionSignatures> versionSignatures;
    std::ifstream file(jsonPath);
    if (!file.is_open()) return versionSignatures;

    std::string content;
    std::string line;
    while (std::getline(file, line)) {
        size_t commentPos = line.find("//");
        if (commentPos != std::string::npos) {
            line = line.substr(0, commentPos);
        }
        content += line + "\n";
    }
    
    try {
        json j = json::parse(content);
        for (const auto& versionEntry : j.items()) {
            std::string version = versionEntry.key();
            VersionSignatures versionSig;
            versionSig.version = version;
            const auto& signatures = versionEntry.value();
            for (const auto& sigEntry : signatures.items()) {
                std::string key = sigEntry.key();
                std::string value = sigEntry.value();
                if (key != "Sig to find" && key != "Sig to patch found Sig with") {
                    SignatureData sig;
                    sig.findPattern = key;
                    sig.replacePattern = value;
                    sig.description = "";
                    versionSig.signatures.push_back(sig);
                }
            }
            versionSignatures[version] = versionSig;
        }
    } catch (...) {}
    return versionSignatures;
}

std::string NormalizeVersion(const std::string& version) {
    size_t lastDot = version.rfind('.');
    if (lastDot == std::string::npos) return version;
    return version.substr(0, lastDot);
}

}