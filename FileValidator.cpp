#include "FileValidator.h"
#include <iostream>
#include <sstream>

bool FileValidator::validate(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    if (!validateSignature(file)) return false;
    if (!validateVersion(file)) return false;
    return true;
}

bool FileValidator::validateSignature(std::istream& in) {
    std::string signature;
    std::getline(in, signature);
    if (!signature.empty() && signature.back() == '\r') signature.pop_back();
    return signature == "STATION_SAVE_V1";
}

bool FileValidator::validateVersion(std::istream& in, int expectedVersion) {
    std::string line;
    std::getline(in, line);
    if (!line.empty() && line.back() == '\r') line.pop_back();

    std::istringstream iss(line);
    std::string key;
    int version = 0;
    if (!(iss >> key >> version) || key != "VERSION") {
        return false;
    }
    return version == expectedVersion;
}

bool FileValidator::validateChecksum(std::istream& in, unsigned int expectedChecksum) {
    return true;
}