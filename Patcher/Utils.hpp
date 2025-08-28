#pragma once
#include <string>
#include <vector>
#include <map>

struct SignatureData {
    std::string findPattern;
    std::string replacePattern;
    std::string description;
};

struct VersionSignatures {
    std::string version;
    std::vector<SignatureData> signatures;
};

namespace Utils {



    bool ProcessAllPatterns(const std::string& filePath, const std::vector<SignatureData>& signatures,
                           int& totalFound, int& totalPatched);

    std::string GetFileVersion(const std::string& filePath);
    std::map<std::string, VersionSignatures> ReadSignaturesFromJson(const std::string& jsonPath);

    std::vector<uint8_t> HexStringToBytes(const std::string& hexString);
    std::vector<uint8_t> CreatePatternFromHex(const std::string& hexPattern);
    std::string NormalizeVersion(const std::string& version);
    bool PatternMatches(const std::vector<uint8_t>& data, const std::vector<uint8_t>& pattern, size_t offset);
}