#include "http_server.hpp"
#include "download_logic.hpp"
#include "json.hpp"
#include "globals.hpp"
using json = nlohmann::json;

void start_server() {
    httplib::Server svr;

svr.Post("/download", [](const httplib::Request& req, httplib::Response& res) {

    try {
        auto j = json::parse(req.body);
        std::string url = j["url"];
        if (!j.contains("url") || !j["url"].is_string()) {
                res.status = 400;
                res.set_content("{\"error\": \"Missing or invalid 'url'\"}", "application/json");
                return;
            }
        std::string id = start_download_thread(url);
        res.status = 200;
        res.set_content("{\"id\": \"" + id + "\"}", "application/json");
    } catch (const std::exception& e) {
        res.status = 400;
        res.set_content("{\"error\": \"Invalid JSON or missing 'url' field\"}", "application/json");
    }
});

svr.Get("/progress", [](const httplib::Request& req, httplib::Response& res) {
    std::string id = req.matches[1];
    std::lock_guard<std::mutex> lock(progress_mutex);

    json j = json::array();
curl_off_t total = 0, downloaded = 0;
double max_elapsed = 0.0;
auto now = std::chrono::steady_clock::now();
    for (const auto& [id, progress] : progress_map) {
    total = 0; downloaded = 0;
    for (const auto& pdata : progress) {
        total += pdata->total_bytes;
        downloaded += pdata->downloaded_bytes;
        std::chrono::duration<double> elapsed = now - pdata->start_time;
        if (elapsed.count() > max_elapsed) {
            max_elapsed = elapsed.count();  // use max to avoid fast parts skewing ETA
        }
    }
    double speed = (max_elapsed > 0) ? downloaded / max_elapsed : 0;
    double eta = (speed > 0 && total > 0) ? (total - downloaded) / speed : -1;
           //int percent = total > 0 ? static_cast<int>(100.0 * downloaded / total) : 0;
            j.push_back({
                {"filename",progress[0]->filename},
                {"downloaded", downloaded},
                {"total_size",total},
                {"speed",speed},
                {"eta",eta}
            }); 
}

    res.set_content(j.dump(), "application/json");
});

svr.Get("/server_status", [](const httplib::Request& req,httplib::Response& res) {
        res.status = 200;
        res.set_content("{\"status\": \"Runing\"}", "application/json");
});

    std::cout << "Server running on http://"<<host<<":"<<port<<"\n";
    svr.listen(host, port);
}

int main(){
    start_server();
    return 0;
}