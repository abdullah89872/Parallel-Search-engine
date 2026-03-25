#include <iostream>
#include <vector>
#include <string>

/**
 * Parallel File Search Engine - Sample C++ File
 * This file demonstrates the search functionality on source code
 */

int main() {
    std::cout << "Parallel Search Engine" << std::endl;
    
    std::vector<std::string> files = {
        "file1.txt",
        "file2.cpp",
        "file3.md"
    };
    
    // Search for patterns in files
    for (const auto& file : files) {
        if (file.find("cpp") != std::string::npos) {
            std::cout << "Found C++ file: " << file << std::endl;
        }
    }
    
    return 0;
}