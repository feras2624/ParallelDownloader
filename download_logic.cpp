// download_logic.cpp
#include "globals.hpp"
#include "download_logic.hpp"


size_t discard_data(void* ptr, size_t size, size_t nmemb, void* userdata) {
    return size * nmemb; // just discard
}



curl_off_t get_file_size(const std::string& url) {
    CURL *curl = curl_easy_init();
    if (!curl) {
        std::cerr << "curl_easy_init() failed.\n";
        return 0;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    //curl_easy_setopt(curl, CURLOPT_NOBODY, 1L); // perform actual HEAD
    curl_easy_setopt(curl, CURLOPT_RANGE, "0-0"); // safer than HEAD
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L); // follow redirects
    curl_easy_setopt(curl, CURLOPT_USERAGENT, (const char*)"ParallelDownloader/1.0");
    curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);
   // curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);
    CURLcode res = curl_easy_perform(curl);
    if (res != CURLE_OK) {
        std::cerr << "Failed to fetch headers: " << curl_easy_strerror(res) << "\n";
        curl_easy_cleanup(curl);
        return 0;
    }
    struct curl_header *hdr;
    CURLHcode res2;
    res2 = curl_easy_header(curl, "Content-Range", 0, CURLH_HEADER, -1, &hdr);
    if (res2 == CURLHE_OK && hdr && hdr->value) {
        std::string header_value(hdr->value);
        std::smatch match;
        std::regex pattern(R"(bytes\s+\d+-\d+/(\d+))");
        if (std::regex_search(header_value, match, pattern)) {
            curl_easy_cleanup(curl);
            return std::stoll(match[1]);
        } else {
            std::cerr << "Content-Range present but couldn't parse size\n";
        }
    } else {
        std::cerr << "Content-Range header not found\n";
    }


    curl_easy_cleanup(curl);
    return 0;
}
curl_off_t get_file_sizeone(const std::string& url) {
    CURL *curl = curl_easy_init();
    if (!curl) {
        std::cerr << "curl_easy_init() failed.\n";
        return 0;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    //curl_easy_setopt(curl, CURLOPT_NOBODY, 1L); // perform actual HEAD
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);// follow redirects
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, discard_data); 
    curl_easy_setopt(curl, CURLOPT_USERAGENT, (const char*)"ParallelDownloader/1.0");
    curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);
    //curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);


    CURLcode res = curl_easy_perform(curl);
    if (res != CURLE_OK) {
        std::cerr << "Failed to fetch headers: " << curl_easy_strerror(res) << "\n";
        curl_easy_cleanup(curl);
        return 0;
    }

    curl_off_t cl = 0;
    res = curl_easy_getinfo(curl, CURLINFO_CONTENT_LENGTH_DOWNLOAD_T, &cl);
    if (res != CURLE_OK) {
        std::cerr << "Failed to get content length: " << curl_easy_strerror(res) << "\n";
        curl_easy_cleanup(curl);
        return 0;
    }

    curl_easy_cleanup(curl);
    return cl;
}


size_t write_data(void *ptr, size_t size, size_t nmemb, FILE *stream) {
    return fwrite(ptr, size, nmemb, stream);
}


std::string get_filename_from_url(const std::string& id ,const std::string& url) {
    // Find the last slash
    size_t pos = url.find_last_of("/\\");
    if (pos == std::string::npos) {
        // No slash found, return the whole URL (fallback)
        return "download_" + id;
    }
    std::string filename =  id + "_"  + url.substr(pos + 1) ;
    if (filename.empty()) {
        // URL ends with a slash, fallback name
        return "download_" + id;
    }
    return filename;
}


void merge_parts(const std::string& output_file, int num_parts) {

    std::filesystem::create_directories("./downloads");  // Ensure directory exists

    std::string full_output_path = "./downloads/" + output_file;
    std::ofstream out(full_output_path, std::ios::binary);

    for (int i = 0; i < num_parts; ++i) {
        std::string filename = "./tmp/" + output_file +"_part_" + std::to_string(i) + ".tmp";
        std::ifstream in(filename, std::ios::binary);
        out << in.rdbuf();
        in.close();
        std::filesystem::remove(filename.c_str());
    }

    out.close();
}



bool supports_range(const std::string& url) {
    CURL* curl = curl_easy_init();
    if (!curl) return false;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    //curl_easy_setopt(curl, CURLOPT_NOBODY, 1L); // perform actual HEAD
    curl_easy_setopt(curl, CURLOPT_RANGE, "0-0"); // safer than HEAD
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, discard_data); // discard output

    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L); // follow redirects
    curl_easy_setopt(curl, CURLOPT_USERAGENT, (const char*)"ParallelDownloader/1.0");
    curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);

    long response_code = 0;
    CURLcode res = curl_easy_perform(curl);
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response_code);

    curl_easy_cleanup(curl);
std::cout<<"\t\t\n\t\t"<<response_code<<" \n";
    return (res == CURLE_OK && response_code == 206);
}





int progress_func(void* ptr,
                  curl_off_t dltotal,
                  curl_off_t dlnow,
                  curl_off_t ultotal,
                  curl_off_t ulnow)
{
    auto* data = static_cast<ProgressData*>(ptr);
    data->total_bytes = dltotal;
    data->downloaded_bytes = dlnow;
    return 0;
}


std::string generate_id() {
    std::stringstream ss;
    for (int i = 0; i < 8; ++i)
        ss << std::hex << std::setw(2) << std::setfill('0') << (rand() % 256);
    return ss.str();
}

int perform_download(const std::string& id,const std::string& url) {
    curl_off_t fs=0;
    if (!supports_range(url)) {
        std::cerr << "Server does not support HTTP Range requests. Parallel download not possible.\n";
         num = 1;
         fs=get_file_sizeone(url);
    }else{fs=get_file_size(url);}
       
       if(fs<=0){
        std::cerr<<"\nget_file_size\n";
        return -1;}

    std::cout<<"Size : "<<static_cast<curl_off_t>(fs)<<" \n";
    std::string output_filename;
    output_filename=get_filename_from_url(id,url);
    curl_off_t chunk_size = fs / num;
    CURLM* multi_handle = curl_multi_init();
    std::vector<DownloadPart> parts;
    std::filesystem::create_directories("./tmp");  // Ensure directory exists

    std::string full_tmp_path;
//std::vector<std::unique_ptr<ProgressData>> progress_data_list;
    {
        std::lock_guard<std::mutex> lock(progress_mutex);
        progress_map.emplace(id, std::vector<std::unique_ptr<ProgressData>>{});
    }


std::string filename;
    for (int i = 0; i < num; ++i) {
        curl_off_t start = i * chunk_size;
        curl_off_t end = (i == num - 1) ? fs - 1 : (start + chunk_size - 1);
        std::string range = std::to_string(start) + "-" + std::to_string(end);
        filename = output_filename +"_part_" + std::to_string(i) + ".tmp";
        full_tmp_path="./tmp/"+filename;
        auto pdata = std::make_unique<ProgressData>();
        pdata->part_id = i;
        pdata->filename= output_filename;
        pdata->start_time = std::chrono::steady_clock::now();


        FILE* file = fopen(full_tmp_path.c_str(), "wb");
        if(!file){
            std::cerr<<"Can't open file !!\n";
            //fclose(file);
            return -1;
        }

        CURL* eh = curl_easy_init();
        if(!eh){
            std::cerr<<"Can't init curl !!\n";
            return -1;
        }
        
        curl_easy_setopt(eh, CURLOPT_URL, url.c_str());
        curl_easy_setopt(eh, CURLOPT_WRITEFUNCTION, write_data);
        curl_easy_setopt(eh, CURLOPT_WRITEDATA, file);
        curl_easy_setopt(eh, CURLOPT_RANGE, range.c_str());
        curl_easy_setopt(eh, CURLOPT_USERAGENT, "ParallelDownloader/1.0");
        curl_easy_setopt(eh, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(eh, CURLOPT_XFERINFOFUNCTION, progress_func);
        curl_easy_setopt(eh, CURLOPT_XFERINFODATA, pdata.get());
        curl_easy_setopt(eh, CURLOPT_NOPROGRESS, 0L);
        curl_multi_add_handle(multi_handle, eh);

        parts.push_back({eh, file, filename});
        //progress_data_list.push_back(std::move(pdata));
                {
            std::lock_guard<std::mutex> lock(progress_mutex);
            progress_map[id].push_back(std::move(pdata));
        }
        std::cout << "Downloading part " << i << " [range: " << range << "]\n";
    }

    int still_running;
    curl_multi_perform(multi_handle, &still_running);
auto start = std::chrono::steady_clock::now();
    while (still_running) {
        int numfds;
        curl_multi_poll(multi_handle, nullptr, 0, 1000, &numfds);
        curl_multi_perform(multi_handle, &still_running);
        //print_total_progress(progress_data_list);
    }
    std::cout << "\n"; 
auto end = std::chrono::steady_clock::now();
std::chrono::duration<double> duration = end - start;
std::cout << "\nDownload completed in " << duration.count() << " seconds.\n";
    for (auto& part : parts) {
        curl_multi_remove_handle(multi_handle, part.handle);
        curl_easy_cleanup(part.handle);
        fclose(part.file);
    }

    curl_multi_cleanup(multi_handle);

merge_parts(output_filename,num);
    //std::this_thread::sleep_for(std::chrono::seconds(3));
    return 0;
}

std::string start_download_thread(const std::string& url) {
    std::string id = generate_id();

    std::thread([url, id]() {
        std::cout << "[" << id << "] Starting download: " << url << std::endl;
        perform_download(id,url);
        {
    std::lock_guard<std::mutex> lock(progress_mutex);
    progress_map.erase(id);  // Clean up
}
        std::cout << "[" << id << "] Download complete." << std::endl;
    }).detach();

    return id;
}