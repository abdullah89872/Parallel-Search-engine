#include "result_aggregator.h"
#include <sstream>
#include <algorithm>

std::string ResultAggregator::format_as_text(const std::vector<SearchResult>& results,
                                             const SearchStats& stats,
                                             const OutputFormat& format) {
    std::ostringstream oss;
    
    oss << "========================================\n";
    oss << "PARALLEL FILE SEARCH RESULTS\n";
    oss << "========================================\n\n";
    
    oss << "Statistics:\n";
    oss << "  Files scanned: " << stats.total_files_scanned << "\n";
    oss << "  Files with matches: " << results.size() << "\n";
    oss << "  Total matches: " << stats.total_matches << "\n";
    oss << "  Search time: " << stats.total_time.count() << " ms\n\n";
    
    size_t result_count = 0;
    for (const auto& result : results) {
        if (format.max_results > 0 && result_count >= format.max_results) {
            oss << "... (showing first " << format.max_results << " results)\n";
            break;
        }
        
        oss << "File: " << result.file_path << "\n";
        
        if (format.show_match_count) {
            oss << "  Matches: " << result.match_count << "\n";
        }
        
        if (format.show_search_time) {
            oss << "  Search time: " << result.search_time.count() << " ms\n";
        }
        
        if (format.show_line_numbers && !result.line_numbers.empty()) {
            oss << "  Lines: ";
            for (size_t i = 0; i < std::min(result.line_numbers.size(), size_t(10)); ++i) {
                if (i > 0) oss << ", ";
                oss << result.line_numbers[i];
            }
            if (result.line_numbers.size() > 10) {
                oss << " ... and " << (result.line_numbers.size() - 10) << " more";
            }
            oss << "\n";
        }
        
        oss << "\n";
        result_count++;
    }
    
    return oss.str();
}

std::string ResultAggregator::format_as_json(const std::vector<SearchResult>& results,
                                            const SearchStats& stats) {
    std::ostringstream oss;
    
    oss << "{\n";
    oss << "  \"statistics\": {\n";
    oss << "    \"total_files_scanned\": " << stats.total_files_scanned << ",\n";
    oss << "    \"files_with_matches\": " << results.size() << ",\n";
    oss << "    \"total_matches\": " << stats.total_matches << ",\n";
    oss << "    \"search_time_ms\": " << stats.total_time.count() << "\n";
    oss << "  },\n";
    oss << "  \"results\": [\n";
    
    for (size_t i = 0; i < results.size(); ++i) {
        const auto& result = results[i];
        oss << "    {\n";
        oss << "      \"file_path\": \"" << escape_json(result.file_path) << "\",\n";
        oss << "      \"match_count\": " << result.match_count << ",\n";
        oss << "      \"search_time_ms\": " << result.search_time.count() << ",\n";
        oss << "      \"line_numbers\": [";
        
        for (size_t j = 0; j < result.line_numbers.size(); ++j) {
            if (j > 0) oss << ", ";
            oss << result.line_numbers[j];
        }
        
        oss << "]\n";
        oss << "    }";
        if (i < results.size() - 1) oss << ",";
        oss << "\n";
    }
    
    oss << "  ]\n";
    oss << "}\n";
    
    return oss.str();
}

std::string ResultAggregator::format_as_csv(const std::vector<SearchResult>& results,
                                           const SearchStats& stats) {
    std::ostringstream oss;
    
    // Header
    oss << "File Path,Match Count,Search Time (ms),Line Numbers\n";
    
    for (const auto& result : results) {
        oss << "\"" << result.file_path << "\",";
        oss << result.match_count << ",";
        oss << result.search_time.count() << ",";
        oss << "\"";
        
        for (size_t i = 0; i < result.line_numbers.size(); ++i) {
            if (i > 0) oss << "; ";
            oss << result.line_numbers[i];
        }
        
        oss << "\"\n";
    }
    
    // Summary
    oss << "\nSummary,,,,,\n";
    oss << "Total Files Scanned,," << stats.total_files_scanned << ",,\n";
    oss << "Files with Matches,," << results.size() << ",,\n";
    oss << "Total Matches,," << stats.total_matches << ",,\n";
    oss << "Search Time (ms),," << stats.total_time.count() << ",,\n";
    
    return oss.str();
}

bool ResultAggregator::save_to_file(const std::string& filename,
                                   const std::string& content) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        return false;
    }
    
    file << content;
    return true;
}

void ResultAggregator::print_summary(const std::vector<SearchResult>& results,
                                    const SearchStats& stats) {
    std::cout << "\n========================================\n";
    std::cout << "SEARCH SUMMARY\n";
    std::cout << "========================================\n";
    std::cout << "Files scanned: " << stats.total_files_scanned << "\n";
    std::cout << "Files with matches: " << results.size() << "\n";
    std::cout << "Total matches found: " << stats.total_matches << "\n";
    std::cout << "Total search time: " << stats.total_time.count() << " ms\n";
    std::cout << "Average time per file: ";
    
    if (stats.total_files_scanned > 0) {
        auto avg = stats.total_time.count() / stats.total_files_scanned;
        std::cout << avg << " ms\n";
    } else {
        std::cout << "N/A\n";
    }
    
    std::cout << "========================================\n";
}

std::string ResultAggregator::escape_json(const std::string& s) {
    std::ostringstream oss;
    for (char c : s) {
        switch (c) {
            case '"': oss << "\\\""; break;
            case '\\': oss << "\\\\"; break;
            case '\b': oss << "\\b"; break;
            case '\f': oss << "\\f"; break;
            case '\n': oss << "\\n"; break;
            case '\r': oss << "\\r"; break;
            case '\t': oss << "\\t"; break;
            default:
                if (c < 0x20) {
                    oss << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c);
                } else {
                    oss << c;
                }
        }
    }
    return oss.str();
}