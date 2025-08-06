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

svr.Get(R"(/progress/(\w+))", [](const httplib::Request& req, httplib::Response& res) {
    std::string id = req.matches[1];
    std::lock_guard<std::mutex> lock(progress_mutex);
    auto it = progress_map.find(id);
    if (it == progress_map.end()) {
        res.status = 404;
        res.set_content("{\"error\": \"Download ID not found\"}", "application/json");
        return;
    }

    curl_off_t total = 0, downloaded = 0;
    for (const auto& pdata : it->second) {
        total += pdata->total_bytes;
        downloaded += pdata->downloaded_bytes;
    }

    int percent = total > 0 ? static_cast<int>(100.0 * downloaded / total) : 0;

    json j;
    j["progress"] = percent;
    res.set_content(j.dump(), "application/json");
});


    std::cout << "Server running on http://"<<host<<":"<<port<<"\n";
    svr.listen(host, port);
}

int main(){
    start_server();
    return 0;
}