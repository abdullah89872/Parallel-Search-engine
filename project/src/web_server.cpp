#include "parallel_search.h"
#include "result_aggregator.h"
#include <httplib.h>
#include <nlohmann/json.hpp>
#include <iostream>
#include <fstream>
#include <sstream>

using json = nlohmann::json;

class SearchServer {
private:
    ParallelSearchEngine engine_;
    
    std::string read_file(const std::string& path) {
        std::ifstream file(path);
        if (!file.is_open()) {
            return "";
        }
        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }
    
    void serve_static_file(const httplib::Request& req, httplib::Response& res, 
                          const std::string& filepath, const std::string& content_type) {
        auto content = read_file(filepath);
        if (content.empty()) {
            res.status = 404;
            res.set_content("File not found", "text/plain");
        } else {
            res.set_content(content, content_type);
        }
    }

public:
    SearchServer() {
        ParallelSearchEngine::Config config;
        config.num_threads = 0; // Auto-detect
        config.case_sensitive = false;
        engine_ = ParallelSearchEngine(config);
    }
    
    void setup_routes(httplib::Server& svr) {
        // Serve frontend files
        svr.Get("/", [this](const httplib::Request& req, httplib::Response& res) {
            serve_static_file(req, res, "frontend/index.html", "text/html");
        });
        
        svr.Get("/style.css", [this](const httplib::Request& req, httplib::Response& res) {
            serve_static_file(req, res, "frontend/style.css", "text/css");
        });
        
        svr.Get("/script.js", [this](const httplib::Request& req, httplib::Response& res) {
            serve_static_file(req, res, "frontend/script.js", "application/javascript");
        });
        
        // Search endpoint
        svr.Post("/api/search", [this](const httplib::Request& req, httplib::Response& res) {
            try {
                auto body = json::parse(req.body);
                
                std::string directory = body.value("directory", ".");
                std::string pattern = body.value("pattern", "*");
                std::string query = body.value("query", "");
                bool case_sensitive = body.value("case_sensitive", false);
                bool whole_word = body.value("whole_word", false);
                
                if (query.empty()) {
                    json error = {{"error", "Search query cannot be empty"}};
                    res.status = 400;
                    res.set_content(error.dump(), "application/json");
                    return;
                }
                
                // Update engine configuration
                ParallelSearchEngine::Config config;
                config.case_sensitive = case_sensitive;
                config.whole_word = whole_word;
                engine_ = ParallelSearchEngine(config);
                
                // Perform search
                auto start_time = std::chrono::high_resolution_clock::now();
                auto results = engine_.search(directory, pattern, query);
                auto stats = engine_.get_stats();
                
                // Prepare JSON response
                json response;
                response["status"] = "success";
                response["statistics"] = {
                    {"total_files_scanned", stats.total_files_scanned},
                    {"files_with_matches", results.size()},
                    {"total_matches", stats.total_matches},
                    {"search_time_ms", stats.total_time.count()}
                };
                
                json results_array = json::array();
                for (const auto& result : results) {
                    json r;
                    r["file_path"] = result.file_path;
                    r["match_count"] = result.match_count;
                    r["line_numbers"] = result.line_numbers;
                    results_array.push_back(r);
                }
                response["results"] = results_array;
                
                res.set_content(response.dump(), "application/json");
                
            } catch (const std::exception& e) {
                json error = {{"error", e.what()}};
                res.status = 500;
                res.set_content(error.dump(), "application/json");
            }
        });
        
        // Health check endpoint
        svr.Get("/api/health", [](const httplib::Request& req, httplib::Response& res) {
            json response = {{"status", "healthy"}, {"timestamp", time(nullptr)}};
            res.set_content(response.dump(), "application/json");
        });
    }
};

int main() {
    httplib::Server svr;
    SearchServer search_server;
    
    search_server.setup_routes(svr);
    
    std::cout << "========================================\n";
    std::cout << "Parallel File Search Engine - Web Server\n";
    std::cout << "========================================\n";
    std::cout << "Server starting on http://localhost:8080\n";
    std::cout << "Press Ctrl+C to stop\n\n";
    
    svr.listen("localhost", 8080);
    
    return 0;
}