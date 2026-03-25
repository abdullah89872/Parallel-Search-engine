cmake_minimum_required(VERSION 3.20)
project(ParallelFileSearchEngine VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Options
option(BUILD_WEB_SERVER "Build web server version" ON)
option(BUILD_TESTS "Build tests" OFF)
option(BUILD_BENCHMARK "Build benchmark" OFF)

# Enable warnings
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Find required packages
if(BUILD_WEB_SERVER)
    # Download cpp-httplib and nlohmann-json using FetchContent
    include(FetchContent)
    
    # nlohmann/json
    FetchContent_Declare(
        json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG v3.11.2
    )
    
    # cpp-httplib
    FetchContent_Declare(
        httplib
        GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
        GIT_TAG v0.14.3
    )
    
    FetchContent_MakeAvailable(json httplib)
endif()

# Core library (shared code)
add_library(core_lib STATIC
    src/file_discovery.cpp
    src/parallel_search.cpp
    src/result_aggregator.cpp
)

target_include_directories(core_lib PUBLIC src)

# Console application
add_executable(file_search_console src/main.cpp)
target_link_libraries(file_search_console core_lib)
target_compile_features(file_search_console PRIVATE cxx_std_20)

# Web server application
if(BUILD_WEB_SERVER)
    add_executable(file_search_web src/web_server.cpp)
    target_link_libraries(file_search_web core_lib json httplib)
    target_compile_features(file_search_web PRIVATE cxx_std_20)
    
    # Copy frontend files to build directory
    add_custom_command(TARGET file_search_web POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/frontend
        $<TARGET_FILE_DIR:file_search_web>/frontend
        COMMENT "Copying frontend files"
    )
endif()

# Tests
if(BUILD_TESTS)
    enable_testing()
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.14.0
    )
    FetchContent_MakeAvailable(googletest)
    
    add_executable(tests tests/test_basic.cpp)
    target_link_libraries(tests core_lib gtest_main)
    include(GoogleTest)
    gtest_discover_tests(tests)
endif()

# Benchmark
if(BUILD_BENCHMARK)
    add_executable(benchmark tests/benchmark.cpp)
    target_link_libraries(benchmark core_lib)
endif()