//  download_logic.hpp

#pragma once
#include <iostream>
#include <curl/curl.h>
#include <string.h>
#include <regex>  
#include <fstream>
#include<chrono>
#include <mutex>
#include <memory>      
#include <vector>
#include <thread>
#include <iomanip>
#include <unordered_map>
#include <filesystem> 





struct DownloadPart {
    CURL* handle;
    FILE* file;
    std::string filename;
};




std::string generate_id();
int perform_download(const std::string& id,const std::string& url);
std::string start_download_thread(const std::string& url);



size_t discard_data(void* ptr, size_t size, size_t nmemb, void* userdata);
std::string get_filename_from_url(const std::string& id,const std::string& url);


curl_off_t get_file_size(const std::string& url);
curl_off_t get_file_sizeone(const std::string& url);


size_t write_data(void *ptr, size_t size, size_t nmemb, FILE *stream);




void merge_parts(const std::string& output_file, int num_parts);


bool supports_range(const std::string& url);



int progress_func(void* ptr,
                  curl_off_t dltotal,
                  curl_off_t dlnow,
                  curl_off_t ultotal,
                  curl_off_t ulnow)
;


