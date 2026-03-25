#include "parallel_search.h"
#include <fstream>
#include <algorithm>
#include <thread>
#include <sstream>
#include <iomanip>

ParallelSearchEngine::ParallelSearchEngine(const Config& config) : config_(config) {
    if (config_.num_threads == 0) {
        config_.num_threads = std::thread::hardware_concurrency();
        if (config_.num_threads == 0) config_.num_threads = 4;
    }
}

ParallelSearchEngine::~ParallelSearchEngine() {
    cancel();
}

std::vector<SearchResult> ParallelSearchEngine::search(const std::string& root_path,
                                                       const std::string& file_pattern,
                                                       const std::string& search_term) {
    auto start_time = std::chrono::high_resolution_clock::now();
    cancelled_ = false;
    
    // Reset statistics
    stats_ = SearchStats{};
    
    // Discover files
    FileDiscovery::SearchOptions discovery_options;
    discovery_options.root_path = root_path;
    discovery_options.file_pattern = file_pattern;
    
    auto files = FileDiscovery::discover_files(discovery_options);
    stats_.total_files_scanned = files.size();
    
    if (files.empty()) {
        return {};
    }
    
    // Create task queue and populate it
    ThreadSafeQueue<fs::path> task_queue;
    for (const auto& file : files) {
        task_queue.push(file);
    }
    
    // Result collection
    std::vector<SearchResult> results;
    std::mutex results_mutex;
    
    // Create worker threads
    workers_.clear();
    for (size_t i = 0; i < config_.num_threads; ++i) {
        workers_.emplace_back([this, &task_queue, &results, &results_mutex, &search_term] {
            worker_thread(task_queue, results, results_mutex, search_term);
        });
    }
    
    // Monitor progress
    size_t last_processed = 0;
    while (!task_queue.empty() && !cancelled_) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        size_t processed = stats_.total_files_scanned - task_queue.size();
        if (processed != last_processed && progress_callback_) {
            progress_callback_(processed, stats_.total_files_scanned);
            last_processed = processed;
        }
    }
    
    // Signal completion and wait for workers
    task_queue.done();
    workers_.clear(); // This will join all threads
    
    // Sort results by relevance
    std::sort(results.begin(), results.end());
    
    // Update statistics
    auto end_time = std::chrono::high_resolution_clock::now();
    stats_.total_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
    stats_.total_matches = std::accumulate(results.begin(), results.end(), 0,
        [](size_t sum, const SearchResult& r) { return sum + r.match_count; });
    
    return results;
}

void ParallelSearchEngine::worker_thread(ThreadSafeQueue<fs::path>& task_queue,
                                         std::vector<SearchResult>& results,
                                         std::mutex& results_mutex,
                                         const std::string& search_term) {
    fs::path file_path;
    
    while (task_queue.pop(file_path) && !cancelled_) {
        SearchResult result;
        result.file_path = file_path.string();
        
        auto start_time = std::chrono::high_resolution_clock::now();
        bool found = search_in_file(file_path, search_term, result);
        auto end_time = std::chrono::high_resolution_clock::now();
        
        result.search_time = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);
        
        if (found) {
            std::lock_guard<std::mutex> lock(results_mutex);
            results.push_back(std::move(result));
        }
    }
}

bool ParallelSearchEngine::search_in_file(const fs::path& file_path,
                                          const std::string& term,
                                          SearchResult& result) {
    std::ifstream file(file_path, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    std::string search_term = config_.case_sensitive ? term : 
                              [&term]() { 
                                  std::string lower = term;
                                  std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
                                  return lower;
                              }();
    
    std::string line;
    size_t line_number = 0;
    bool found = false;
    
    while (std::getline(file, line)) {
        line_number++;
        
        std::string search_line = config_.case_sensitive ? line :
                                  [&line]() {
                                      std::string lower = line;
                                      std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
                                      return lower;
                                  }();
        
        size_t count = 0;
        size_t pos = 0;
        
        if (config_.whole_word) {
            // Whole word search
            std::string word;
            std::istringstream iss(search_line);
            while (iss >> word) {
                if (word == search_term) {
                    count++;
                }
            }
        } else {
            // Substring search
            while ((pos = search_line.find(search_term, pos)) != std::string::npos) {
                count++;
                pos += search_term.length();
            }
        }
        
        if (count > 0) {
            found = true;
            result.match_count += count;
            result.line_numbers.push_back(line_number);
        }
        
        // Early exit if we've found enough matches (optional optimization)
        if (result.match_count > 1000 && !cancelled_) {
            break;
        }
    }
    
    return found;
}