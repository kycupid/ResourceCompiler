#include <iostream>
#include <fstream>
#include <vector>
#include <iomanip>
#include <string>
#include <algorithm>
#include <cctype>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <limits.h>
#endif

std::filesystem::path getExecutableDirectory() {
#ifdef _WIN32
    char buffer[MAX_PATH];
    DWORD len = GetModuleFileNameA(NULL, buffer, MAX_PATH);
    if (len == 0 || len == MAX_PATH) {
        return std::filesystem::current_path();
    }
    return std::filesystem::path(std::string(buffer, len)).parent_path();
#else
    char buffer[PATH_MAX];
    ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (len == -1) {
        return std::filesystem::current_path();
    }
    buffer[len] = '\0';
    return std::filesystem::path(std::string(buffer, len)).parent_path();
#endif
}

// Make a valid C identifier from a filename stem
std::string sanitizeIdentifier(const std::string& name) {
    std::string out;
    out.reserve(name.size());
    for (char c : name) {
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') {
            out.push_back(c);
        } else {
            out.push_back('_');
        }
    }
    if (!out.empty() && std::isdigit(static_cast<unsigned char>(out[0]))) {
        out.insert(out.begin(), '_');
    }
    if (out.empty()) {
        out = "data";
    }
    return out;
}

void convertToByteArray(const std::string& inputFilePath, const std::string& outputFilePath, const std::string& arrayName) {
    std::ifstream inputFile(inputFilePath, std::ios::binary);
    if (!inputFile) {
        std::cerr << "Error: Could not open input file " << inputFilePath << std::endl;
        return;
    }

    std::vector<unsigned char> buffer((std::istreambuf_iterator<char>(inputFile)), std::istreambuf_iterator<char>());

    std::ofstream outputFile(outputFilePath);
    if (!outputFile) {
        std::cerr << "Error: Could not open output file " << outputFilePath << std::endl;
        return;
    }

    outputFile << "#pragma once" << std::endl << std::endl;
    outputFile << "// Generated from: " << inputFilePath << std::endl;
    outputFile << "unsigned char " << arrayName << "[] = {" << std::endl;

    for (size_t i = 0; i < buffer.size(); ++i) {
        unsigned int byteVal = static_cast<unsigned int>(buffer[i]) & 0xFFu;
        outputFile << "0x" << std::hex << std::setw(2) << std::setfill('0') << byteVal;
        if (i != buffer.size() - 1) {
            outputFile << ",";
        }
        if ((i + 1) % 12 == 0) {
            outputFile << std::endl;
        } else {
            outputFile << " ";
        }
    }

    outputFile << std::endl << "};" << std::endl;
    outputFile << std::dec << std::endl;
    outputFile << "unsigned int " << arrayName << "_len = " << buffer.size() << ";" << std::endl;

    std::cout << "Converted: " << inputFilePath << " -> " << outputFilePath << std::endl;
}

int main() {
    auto exeDir = getExecutableDirectory();
    std::cout << "Scanning directory: " << exeDir.string() << std::endl;

    const std::vector<std::string> exts = {".png", ".jpg", ".jpeg", ".bmp", ".gif", ".ico", ".webp",".mp3",".mp4",".wav",".ttf"};

    for (const auto& entry : std::filesystem::directory_iterator(exeDir)) {
        if (!entry.is_regular_file()) continue;
        auto path = entry.path();
        auto ext = path.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c){ return std::tolower(c); });
        if (std::find(exts.begin(), exts.end(), ext) == exts.end()) continue;

        auto stem = path.stem().string();
        auto arrayName = sanitizeIdentifier(stem);
        auto headerPath = exeDir / (stem + ".h");

        convertToByteArray(path.string(), headerPath.string(), arrayName);
    }

    std::cout << "Done." << std::endl;
    return 0;
}
