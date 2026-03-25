# Parallel File Search Engine Documentation

## Overview
This is a high-performance file search engine that uses parallel processing to search through files quickly.

## Features
- **Parallel Processing**: Uses multiple threads to scan files concurrently
- **Pattern Matching**: Supports wildcards (* and ?) for file selection
- **Flexible Search**: Case-sensitive, whole-word, and substring search options
- **Multiple Output Formats**: Text, JSON, and CSV output

## Usage Example
```bash
./file_search_console --path /home/user/docs --pattern "*.txt" --term "parallel"