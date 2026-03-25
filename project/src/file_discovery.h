#ifndef FILE_DISCOVERY_H
#define FILE_DISCOVERY_H

#include <string>
#include <vector>
#include <filesystem>

namespace fs = std::filesystem;

class FileDiscovery {
public:
    struct SearchOptions {
        std::string root_path;
        std::string file_pattern = "*";
        bool recursive = true;
        bool follow_symlinks = false;
        size_t max_depth = 0; // 0 means unlimited
    };

    /**
     * Discovers files matching the pattern in the given directory
     * @param options Search configuration
     * @return Vector of discovered file paths
     */
    static std::vector<fs::path> discover_files(const SearchOptions& options);
    
    /**
     * Checks if a file matches the given pattern
     * @param path File path to check
     * @param pattern Pattern to match (supports * and ? wildcards)
     * @return True if file matches pattern
     */
    static bool matches_pattern(const fs::path& path, const std::string& pattern);
    
    /**
     * Validates if a path is searchable (exists, readable, etc.)
     * @param path Path to validate
     * @return True if path is searchable
     */
    static bool is_searchable(const fs::path& path);

private:
    static void discover_recursive(const fs::path& current_path, 
                                   const SearchOptions& options,
                                   std::vector<fs::path>& results,
                                   size_t current_depth);
    
    static bool wildcard_match(const std::string& text, const std::string& pattern);
};

#endif // FILE_DISCOVERY_H