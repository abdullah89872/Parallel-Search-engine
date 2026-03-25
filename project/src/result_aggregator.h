#ifndef RESULT_AGGREGATOR_H
#define RESULT_AGGREGATOR_H

#include "parallel_search.h"
#include <vector>
#include <string>
#include <fstream>
#include <iomanip>

class ResultAggregator {
public:
    struct OutputFormat {
        bool show_line_numbers = true;
        bool show_match_count = true;
        bool show_search_time = false;
        size_t max_results = 0; // 0 = unlimited
        std::string output_file = "";
    };
    
    /**
     * Format results as text
     */
    static std::string format_as_text(const std::vector<SearchResult>& results,
                                     const SearchStats& stats,
                                     const OutputFormat& format);
    
    /**
     * Format results as JSON
     */
    static std::string format_as_json(const std::vector<SearchResult>& results,
                                     const SearchStats& stats);
    
    /**
     * Format results as CSV
     */
    static std::string format_as_csv(const std::vector<SearchResult>& results,
                                    const SearchStats& stats);
    
    /**
     * Save results to file
     */
    static bool save_to_file(const std::string& filename,
                            const std::string& content);
    
    /**
     * Print summary to console
     */
    static void print_summary(const std::vector<SearchResult>& results,
                             const SearchStats& stats);
    
private:
    static std::string escape_json(const std::string& s);
};

#endif // RESULT_AGGREGATOR_H