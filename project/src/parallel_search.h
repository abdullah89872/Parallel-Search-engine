#ifndef PARALLEL_SEARCH_H
#define PARALLEL_SEARCH_H

#include "thread_safe_queue.h"
#include "file_discovery.h"
#include <string>
#include <vector>
#include <future>
#include <atomic>
#include <chrono>

struct SearchResult {
    std::string file_path;
    size_t match_count = 0;
    std::vector<size_t> line_numbers;
    std::chrono::milliseconds search_time{0};
    
    bool operator<(const SearchResult& other) const {
        return match_count > other.match_count; // Sort by relevance
    }
};

struct SearchStats {
    size_t total_files_scanned = 0;
    size_t total_matches = 0;
    std::chrono::milliseconds total_time{0};
    size_t peak_memory_usage = 0;
};

class ParallelSearchEngine {
public:
    struct Config {
        size_t num_threads = 0; // 0 = auto-detect
        bool case_sensitive = false;
        bool whole_word = false;
        bool regex_mode = false;
        size_t buffer_size = 8192; // Buffer size for file reading
    };
    
    ParallelSearchEngine(const Config& config = {});
    ~ParallelSearchEngine();
    
    /**
     * Search for a term in files matching the pattern
     * @param root_path Directory to search in
     * @param file_pattern File pattern to match
     * @param search_term Term to search for
     * @return Vector of search results
     */
    std::vector<SearchResult> search(const std::string& root_path,
                                     const std::string& file_pattern,
                                     const std::string& search_term);
    
    /**
     * Get search statistics
     */
    SearchStats get_stats() const { return stats_; }
    
    /**
     * Cancel ongoing search
     */
    void cancel() { cancelled_ = true; }
    
    /**
     * Set callback for progress updates
     */
    void set_progress_callback(std::function<void(size_t, size_t)> callback) {
        progress_callback_ = callback;
    }

private:
    void worker_thread(ThreadSafeQueue<fs::path>& task_queue,
                       std::vector<SearchResult>& results,
                       std::mutex& results_mutex,
                       const std::string& search_term);
    
    bool search_in_file(const fs::path& file_path, 
                       const std::string& term,
                       SearchResult& result);
    
    size_t count_occurrences(const std::string& content, 
                            const std::string& term,
                            size_t start_line = 0);
    
    Config config_;
    SearchStats stats_;
    std::atomic<bool> cancelled_{false};
    std::function<void(size_t, size_t)> progress_callback_;
    std::vector<std::jthread> workers_;
};

#endif // PARALLEL_SEARCH_H