//      TODO
// curl multi DONE
// check for fail
// support one part   DONE
// add progress bar  DONE
// add time  DONE

#include <iostream>
#include <curl/curl.h>
#include <string.h>
#include <regex>  
#include <fstream>
#include<chrono>
#include <mutex>
#include <memory>      // for std::unique_ptr, std::make_unique
#include <vector>

int num = 4;
std::string url;
std::mutex progress_mutex;
std::string output_filename = "output";


struct ProgressData {
    int part_id;
    curl_off_t total_bytes = 0;
    curl_off_t downloaded_bytes = 0;
    std::chrono::steady_clock::time_point start_time;
};
struct DownloadPart {
    CURL* handle;
    FILE* file;
    std::string filename;
};

bool is_number(const std::string& s) {
    for (char c : s)
        if (!std::isdigit(c))
            return false;
    return !s.empty();
}
size_t discard_data(void* ptr, size_t size, size_t nmemb, void* userdata) {
    return size * nmemb; // just discard
}


std::string get_filename(const std::string& path) {
    size_t pos = path.find_last_of("/\\");
    return (pos == std::string::npos) ? path : path.substr(pos + 1);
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

int parse_arg(int argc, char* argv[]) {
    for (int i = 1; i < argc; i++) {
        if (argv[i][0] != '-' || argv[i][1] == '\0')
            return 0;

        char opt = argv[i][1];
        switch (opt) {
            case 'n':
                if (i + 1 >= argc || !is_number(argv[i + 1]))
                    return 0;
                num = std::stoi(argv[++i]);
                break;
            case 'u':
                if (i + 1 >= argc)
                    return 0;
                url = argv[++i];
                break;
            case 'o':
                if (i + 1 >= argc)
                return 0;
                output_filename = argv[++i];
                break;
            default:
                std::cerr << "Unknown option: " << opt << "\n";
                return 0;
        }
    }

    std::cout << "NUM : " << num << "\nURL : " << url << "\n";
    return 1;
}


size_t write_data(void *ptr, size_t size, size_t nmemb, FILE *stream) {
    return fwrite(ptr, size, nmemb, stream);
}


void usage(std::string pname){
    std::string exe = get_filename(pname);
    std::cerr << "\n"
              << "\t=====================\n"
              << "\t Parallel Downloader\n"
              << "\t=====================\n"
              << "Usage:\n"
              << "  " << exe << " -n <num_chunks> -u <URL>\n\n"
              << "Options:\n"
              << "  -n <num_chunks>   Number of chunks/threads to download in parallel (default. , 4)\n"
              << "  -u <URL>          The full URL of the file to download\n\n"
              << "Example:\n"
              << "  " <<exe << " -n 4 -u https://example.com/file.zip\n\n"; 
}


void merge_parts(const std::string& output_file, int num_parts) {
    std::ofstream out(output_file, std::ios::binary);

    for (int i = 0; i < num_parts; ++i) {
        std::string filename = "part" + std::to_string(i) + ".tmp";
        std::ifstream in(filename, std::ios::binary);
        out << in.rdbuf();
        in.close();
        std::remove(filename.c_str());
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

/*int progress_func(void* ptr,
                  curl_off_t dltotal,
                  curl_off_t dlnow,
                  curl_off_t ultotal,
                  curl_off_t ulnow)
{
    auto* data = static_cast<ProgressData*>(ptr);
    data->total_bytes = dltotal;
    data->downloaded_bytes = dlnow;

    auto now = std::chrono::steady_clock::now();
    std::chrono::duration<double> elapsed = now - data->start_time;

    double speed = dlnow / elapsed.count();  // bytes/sec

    double eta = (dltotal > 0 && speed > 0) ? (dltotal - dlnow) / speed : -1;

    int percent = (dltotal > 0) ? static_cast<int>((100.0 * dlnow) / dltotal) : 0;
    {
    std::lock_guard<std::mutex> lock(progress_mutex);
    std::cout << "\r[Part " << data->part_id
              << "] " << percent << "% | "
              << dlnow << "/" << dltotal << " bytes | "
              << "Speed: " << static_cast<int>(speed) << " B/s | "
              << "ETA: " << (eta >= 0 ? static_cast<int>(eta) : -1) << "s     "
              << std::flush;

    }

    return 0;
}*/
static int last_percent = -1;
void print_total_progress(const std::vector<std::unique_ptr<ProgressData>>& data_list) {
    curl_off_t total_downloaded = 0;
    curl_off_t total_size = 0;
    double max_elapsed = 0.0;

    auto now = std::chrono::steady_clock::now();

    for (const auto& data : data_list) {
        total_downloaded += data->downloaded_bytes;
        total_size += data->total_bytes;

        std::chrono::duration<double> elapsed = now - data->start_time;
        if (elapsed.count() > max_elapsed) {
            max_elapsed = elapsed.count();  // use max to avoid fast parts skewing ETA
        }
    }

    double speed = (max_elapsed > 0) ? total_downloaded / max_elapsed : 0;
    double eta = (speed > 0 && total_size > 0) ? (total_size - total_downloaded) / speed : -1;
    int percent = (total_size > 0) ? static_cast<int>((100.0 * total_downloaded) / total_size) : 0;

    std::lock_guard<std::mutex> lock(progress_mutex);
    if (percent != last_percent) {
    last_percent = percent;
    std::cout << "\r[Total] "
              << percent << "% | "
              << total_downloaded << "/" << total_size << " bytes | "
              << "Speed: " << static_cast<int>(speed) << " B/s | "
              << "ETA: " << (eta >= 0 ? static_cast<int>(eta) : -1) << "s     "
              << std::flush;}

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

int main(int argc, char* argv[]) {
    if (argc<5 ||  !parse_arg(argc,argv)){
        usage(argv[0]);
       return 1;}
    curl_global_init(CURL_GLOBAL_DEFAULT);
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

    curl_off_t chunk_size = fs / num;
    CURLM* multi_handle = curl_multi_init();
    std::vector<DownloadPart> parts;
std::vector<std::unique_ptr<ProgressData>> progress_data_list;

    for (int i = 0; i < num; ++i) {
        curl_off_t start = i * chunk_size;
        curl_off_t end = (i == num - 1) ? fs - 1 : (start + chunk_size - 1);
        std::string range = std::to_string(start) + "-" + std::to_string(end);
        std::string filename = "part" + std::to_string(i) + ".tmp";

        auto pdata = std::make_unique<ProgressData>();
        pdata->part_id = i;
        pdata->start_time = std::chrono::steady_clock::now();


        FILE* file = fopen(filename.c_str(), "wb");
        if(!file){
            std::cerr<<"Can't open file !!\n";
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
        progress_data_list.push_back(std::move(pdata));
        std::cout << "Downloading part " << i << " [range: " << range << "]\n";
    }

    int still_running;
    curl_multi_perform(multi_handle, &still_running);
auto start = std::chrono::steady_clock::now();
    while (still_running) {
        int numfds;
        curl_multi_poll(multi_handle, nullptr, 0, 1000, &numfds);
        curl_multi_perform(multi_handle, &still_running);
        print_total_progress(progress_data_list);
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
    curl_global_cleanup();
    return 0;
}
