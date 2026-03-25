#include "parallel_search.h"
#include "result_aggregator.h"
#include <iostream>
#include <string>
#include <cxxopts.hpp> // We'll need to add this dependency

int main(int argc, char* argv[]) {
    // Parse command line arguments
    std::string root_path = ".";
    std::string file_pattern = "*";
    std::string search_term;
    bool case_sensitive = false;
    bool whole_word = false;
    size_t num_threads = 0;
    std::string output_format = "text";
    std::string output_file;
    bool show_progress = true;
    
    // Simple argument parsing (you can replace with cxxopts if desired)
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--path" && i+1 < argc) root_path = argv[++i];
        else if (arg == "--pattern" && i+1 < argc) file_pattern = argv[++i];
        else if (arg == "--term" && i+1 < argc) search_term = argv[++i];
        else if (arg == "--case-sensitive") case_sensitive = true;
        else if (arg == "--whole-word") whole_word = true;
        else if (arg == "--threads" && i+1 < argc) num_threads = std::stoul(argv[++i]);
        else if (arg == "--format" && i+1 < argc) output_format = argv[++i];
        else if (arg == "--output" && i+1 < argc) output_file = argv[++i];
        else if (arg == "--no-progress") show_progress = false;
        else if (arg == "--help") {
            std::cout << "Parallel File Search Engine\n\n";
            std::cout << "Usage: " << argv[0] << " [options]\n\n";
            std::cout << "Options:\n";
            std::cout << "  --path <path>           Root directory to search (default: current)\n";
            std::cout << "  --pattern <pattern>     File pattern (default: *)\n";
            std::cout << "  --term <term>           Search term (required)\n";
            std::cout << "  --case-sensitive        Enable case-sensitive search\n";
            std::cout << "  --whole-word            Match whole words only\n";
            std::cout << "  --threads <num>         Number of threads (default: CPU cores)\n";
            std::cout << "  --format <text|json|csv> Output format (default: text)\n";
            std::cout << "  --output <file>         Save results to file\n";
            std::cout << "  --no-progress           Disable progress display\n";
            std::cout << "  --help                  Show this help message\n";
            return 0;
        }
    }
    
    if (search_term.empty()) {
        std::cerr << "Error: Search term is required. Use --term <term>\n";
        return 1;
    }
    
    // Configure search engine
    ParallelSearchEngine::Config config;
    config.num_threads = num_threads;
    config.case_sensitive = case_sensitive;
    config.whole_word = whole_word;
    
    ParallelSearchEngine engine(config);
    
    // Set progress callback
    if (show_progress) {
        engine.set_progress_callback([](size_t processed, size_t total) {
            int percent = (processed * 100) / total;
            std::cout << "\rProgress: " << percent << "% (" << processed << "/" << total << ")" << std::flush;
        });
    }
    
    std::cout << "Searching for '" << search_term << "' in " << root_path << "\n";
    std::cout << "File pattern: " << file_pattern << "\n";
    std::cout << "Using " << (config.num_threads ? std::to_string(config.num_threads) : "auto") << " threads\n\n";
    
    // Perform search
    auto results = engine.search(root_path, file_pattern, search_term);
    
    if (show_progress) {
        std::cout << "\n\n";
    }
    
    // Format results
    ResultAggregator::OutputFormat format;
    format.show_line_numbers = true;
    format.show_match_count = true;
    format.show_search_time = false;
    format.max_results = 0;
    
    std::string output;
    if (output_format == "json") {
        output = ResultAggregator::format_as_json(results, engine.get_stats());
    } else if (output_format == "csv") {
        output = ResultAggregator::format_as_csv(results, engine.get_stats());
    } else {
        output = ResultAggregator::format_as_text(results, engine.get_stats(), format);
    }
    
    // Output results
    if (output_file.empty()) {
        std::cout << output;
    } else {
        if (ResultAggregator::save_to_file(output_file, output)) {
            std::cout << "Results saved to: " << output_file << "\n";
        } else {
            std::cerr << "Error: Could not save to file: " << output_file << "\n";
        }
    }
    
    ResultAggregator::print_summary(results, engine.get_stats());
    
    return 0;
}