//globals.cpp

#include "globals.hpp"


std::mutex progress_mutex;
std::unordered_map<std::string, std::vector<std::unique_ptr<ProgressData>>> progress_map;
int num = 4;
//std::string url;
std::string output_filename = "output";


