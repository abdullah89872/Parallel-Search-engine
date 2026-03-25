#include <gtest/gtest.h>
#include "parallel_search.h"
#include "file_discovery.h"
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

class SearchEngineTest : public ::testing::Test {
protected:
    void SetUp() override {
        test_dir_ = fs::temp_directory_path() / "search_test";
        fs::create_directories(test_dir_);
        
        // Create test files
        create_test_file("file1.txt", "Hello world\nThis is a test\nHello again");
        create_test_file("file2.txt", "Different content\nNo matches here");
        create_test_file("file3.cpp", "// Hello in code\nint main() { return 0; }");
        create_test_file("subdir/file4.txt", "Hello from subdirectory");
    }
    
    void TearDown() override {
        fs::remove_all(test_dir_);
    }
    
    void create_test_file(const std::string& path, const std::string& content) {
        fs::path full_path = test_dir_ / path;
        fs::create_directories(full_path.parent_path());
        std::ofstream file(full_path);
        file << content;
    }
    
    fs::path test_dir_;
};

TEST_F(SearchEngineTest, FileDiscoveryFindsAllFiles) {
    FileDiscovery::SearchOptions options;
    options.root_path = test_dir_.string();
    options.file_pattern = "*";
    
    auto files = FileDiscovery::discover_files(options);
    EXPECT_EQ(files.size(), 4);
}

TEST_F(SearchEngineTest, FileDiscoveryRespectsPattern) {
    FileDiscovery::SearchOptions options;
    options.root_path = test_dir_.string();
    options.file_pattern = "*.txt";
    
    auto files = FileDiscovery::discover_files(options);
    EXPECT_EQ(files.size(), 2);
}

TEST_F(SearchEngineTest, ParallelSearchFindsMatches) {
    ParallelSearchEngine::Config config;
    config.num_threads = 2;
    
    ParallelSearchEngine engine(config);
    auto results = engine.search(test_dir_.string(), "*.txt", "Hello");
    
    EXPECT_GT(results.size(), 0);
    
    bool found = false;
    for (const auto& result : results) {
        if (result.file_path.find("file1.txt") != std::string::npos) {
            found = true;
            EXPECT_GT(result.match_count, 0);
            EXPECT_GT(result.line_numbers.size(), 0);
            break;
        }
    }
    EXPECT_TRUE(found);
}

TEST_F(SearchEngineTest, CaseSensitiveSearch) {
    ParallelSearchEngine::Config config;
    config.case_sensitive = true;
    
    ParallelSearchEngine engine(config);
    auto results = engine.search(test_dir_.string(), "*.txt", "hello");
    
    // Should not find "Hello" with case sensitivity
    bool found = false;
    for (const auto& result : results) {
        if (result.file_path.find("file1.txt") != std::string::npos) {
            found = true;
            break;
        }
    }
    EXPECT_FALSE(found);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}