//globals.hpp


#pragma once
#include <string>
#include <mutex>
#include <unordered_map>
#include <memory>
#include <vector>
#include <chrono>
#include <curl/curl.h>
struct ProgressData {
    int part_id;
    curl_off_t total_bytes = 0;
    curl_off_t downloaded_bytes = 0;
    std::chrono::steady_clock::time_point start_time;
};

extern std::mutex progress_mutex;
extern std::unordered_map<std::string, std::vector<std::unique_ptr<ProgressData>>> progress_map;
extern int num;
extern std::string output_filename;
