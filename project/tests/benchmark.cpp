#include "parallel_search.h"
#include <iostream>
#include <chrono>
#include <vector>
#include <iomanip>

void benchmark_search(const std::string& directory, 
                     const std::string& pattern,
                     const std::string& term) {
    std::cout << "\n========================================\n";
    std::cout << "BENCHMARK: Searching for '" << term << "'\n";
    std::cout << "Directory: " << directory << "\n";
    std::cout << "Pattern: " << pattern << "\n";
    std::cout << "========================================\n\n";
    
    std::vector<size_t> thread_counts = {1, 2, 4, 8, 16};
    
    std::cout << std::setw(10) << "Threads" 
              << std::setw(15) << "Time (ms)" 
              << std::setw(15) << "Speedup" 
              << std::setw(20) << "Files/sec" << "\n";
    std::cout << std::string(60, '-') << "\n";
    
    double baseline_time = 0;
    
    for (size_t threads : thread_counts) {
        ParallelSearchEngine::Config config;
        config.num_threads = threads;
        
        ParallelSearchEngine engine(config);
        
        auto start = std::chrono::high_resolution_clock::now();
        auto results = engine.search(directory, pattern, term);
        auto end = std::chrono::high_resolution_clock::now();
        
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        auto stats = engine.get_stats();
        
        double time_ms = duration.count();
        double speedup = (baseline_time == 0) ? 1.0 : baseline_time / time_ms;
        double files_per_sec = (stats.total_files_scanned * 1000.0) / time_ms;
        
        if (threads == 1) {
            baseline_time = time_ms;
        }
        
        std::cout << std::setw(10) << threads
                  << std::setw(15) << std::fixed << std::setprecision(2) << time_ms
                  << std::setw(15) << std::fixed << std::setprecision(2) << speedup
                  << std::setw(20) << std::fixed << std::setprecision(0) << files_per_sec << "\n";
    }
    
    std::cout << "\n";
}

int main(int argc, char* argv[]) {
    std::string directory = ".";
    std::string pattern = "*";
    std::string term = "TODO";
    
    if (argc > 1) directory = argv[1];
    if (argc > 2) pattern = argv[2];
    if (argc > 3) term = argv[3];
    
    std::cout << "Parallel File Search Engine - Benchmark\n";
    std::cout << "========================================\n";
    
    benchmark_search(directory, pattern, term);
    
    return 0;
}