#include "file_discovery.h"
#include <algorithm>
#include <fstream>
#include <iostream>

std::vector<fs::path> FileDiscovery::discover_files(const SearchOptions& options) {
    std::vector<fs::path> results;
    
    if (!is_searchable(options.root_path)) {
        return results;
    }
    
    fs::path root(options.root_path);
    
    if (options.recursive) {
        discover_recursive(root, options, results, 0);
    } else {
        try {
            for (const auto& entry : fs::directory_iterator(root)) {
                if (entry.is_regular_file() && matches_pattern(entry.path(), options.file_pattern)) {
                    results.push_back(entry.path());
                }
            }
        } catch (const fs::filesystem_error& e) {
            std::cerr << "Error accessing directory: " << e.what() << std::endl;
        }
    }
    
    return results;
}

void FileDiscovery::discover_recursive(const fs::path& current_path,
                                       const SearchOptions& options,
                                       std::vector<fs::path>& results,
                                       size_t current_depth) {
    if (options.max_depth > 0 && current_depth >= options.max_depth) {
        return;
    }
    
    try {
        for (const auto& entry : fs::directory_iterator(current_path)) {
            if (entry.is_regular_file()) {
                if (matches_pattern(entry.path(), options.file_pattern)) {
                    results.push_back(entry.path());
                }
            } else if (entry.is_directory()) {
                if (options.follow_symlinks || !fs::is_symlink(entry)) {
                    discover_recursive(entry.path(), options, results, current_depth + 1);
                }
            }
        }
    } catch (const fs::filesystem_error& e) {
        std::cerr << "Error accessing " << current_path << ": " << e.what() << std::endl;
    }
}

bool FileDiscovery::matches_pattern(const fs::path& path, const std::string& pattern) {
    if (pattern == "*" || pattern.empty()) {
        return true;
    }
    
    std::string filename = path.filename().string();
    
    // Split pattern by comma for multiple patterns
    size_t start = 0;
    size_t end = pattern.find(',');
    
    while (end != std::string::npos) {
        std::string single_pattern = pattern.substr(start, end - start);
        if (wildcard_match(filename, single_pattern)) {
            return true;
        }
        start = end + 1;
        end = pattern.find(',', start);
    }
    
    // Check last pattern
    std::string last_pattern = pattern.substr(start);
    return wildcard_match(filename, last_pattern);
}

bool FileDiscovery::wildcard_match(const std::string& text, const std::string& pattern) {
    // Simple wildcard matching with * and ?
    size_t text_pos = 0, pattern_pos = 0;
    size_t star_pos = std::string::npos;
    size_t match_pos = 0;
    
    while (text_pos < text.size()) {
        if (pattern_pos < pattern.size() && 
            (pattern[pattern_pos] == '?' || pattern[pattern_pos] == text[text_pos])) {
            text_pos++;
            pattern_pos++;
        } else if (pattern_pos < pattern.size() && pattern[pattern_pos] == '*') {
            star_pos = pattern_pos;
            match_pos = text_pos;
            pattern_pos++;
        } else if (star_pos != std::string::npos) {
            pattern_pos = star_pos + 1;
            match_pos++;
            text_pos = match_pos;
        } else {
            return false;
        }
    }
    
    while (pattern_pos < pattern.size() && pattern[pattern_pos] == '*') {
        pattern_pos++;
    }
    
    return pattern_pos == pattern.size();
}

bool FileDiscovery::is_searchable(const fs::path& path) {
    if (!fs::exists(path)) {
        return false;
    }
    
    // Check if we can read the directory
    std::error_code ec;
    auto status = fs::status(path, ec);
    if (ec) {
        return false;
    }
    
    // Check permissions (simplified)
    auto perms = status.permissions();
    return (perms & fs::perms::owner_read) != fs::perms::none;
}