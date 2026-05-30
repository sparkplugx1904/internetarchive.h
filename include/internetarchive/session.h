#pragma once
#include <string>
#include <memory>
#include <map>
#include <set>
#include <functional>
#include <httplib.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace internetarchive {

class Item;
class Search;
class Collection;
struct CatalogTask;

class ArchiveSession {
public:
    ArchiveSession(const json& config = {},
                   const std::string& config_file = "",
                   bool debug = false);

    // HTTP methods
    httplib::Result get(const std::string& path,
                        const httplib::Params& params = {},
                        const httplib::Headers& extra_headers = {}) const;

    httplib::Result post(const std::string& path,
                         const httplib::Params& params = {},
                         const std::string& body = "",
                         const httplib::Headers& extra_headers = {},
                         const std::string& content_type = "") const;

    httplib::Result put(const std::string& path,
                        const httplib::Params& params = {},
                        const std::string& body = "",
                        const httplib::Headers& extra_headers = {}) const;

    httplib::Result del(const std::string& path,
                        const httplib::Params& params = {},
                        const httplib::Headers& extra_headers = {}) const;

    // Core API methods
    Item get_item(const std::string& identifier,
                  const json& item_metadata = {},
                  const json& request_kwargs = {}) const;

    json get_metadata(const std::string& identifier,
                      const json& request_kwargs = {}) const;

    Search search_items(const std::string& query,
                        const std::vector<std::string>& fields = {},
                        const std::vector<std::string>& sorts = {},
                        const json& params = {},
                        bool full_text_search = false,
                        bool dsl_fts = false,
                        const json& request_kwargs = {},
                        int max_retries = 5) const;

    std::set<CatalogTask> get_tasks(const std::string& identifier = "",
                                     const json& params = {},
                                     const json& request_kwargs = {}) const;

    std::vector<CatalogTask> get_tasks_list(const std::string& identifier = "",
                                              const json& params = {},
                                              const json& request_kwargs = {}) const;

    httplib::Result submit_task(const std::string& identifier,
                                 const std::string& cmd,
                                 const std::string& comment = "",
                                 int priority = 0,
                                 const json& data = {},
                                 const httplib::Headers& headers = {},
                                 bool reduced_priority = false,
                                 const json& request_kwargs = {}) const;

    json get_tasks_summary(const std::string& identifier = "",
                           const json& params = {},
                           const json& request_kwargs = {}) const;

    bool s3_is_overloaded(const std::string& identifier = "",
                          const std::string& access_key = "",
                          const json& request_kwargs = {}) const;

    // Connection info
    struct ConnectionInfo {
        std::string src;
        std::string dst;
        std::string src_ip;
        int src_port = 0;
        std::string dst_ip;
        int dst_port = 0;
    };
    ConnectionInfo get_connection_info() const;

    // Properties
    std::string protocol;
    std::string host;
    std::string access_key;
    std::string secret_key;
    std::string user_email;
    bool secure;
    json config;
    httplib::Headers headers;
    int max_retries = 3;

    // User agent
    std::string user_agent;

    static std::string generate_user_agent(const std::string& access_key = "",
                                            const std::string& suffix = "");

    // Logging
    void set_file_logger(const std::string& log_level, const std::string& path,
                         const std::string& logger_name = "internetarchive");
    void set_stream_logger(const std::string& log_level,
                           const std::string& logger_name = "internetarchive");

    // Auth
    std::string whoami() const;

private:
    mutable std::unique_ptr<httplib::Client> http_client_;
    mutable std::unique_ptr<httplib::Client> s3_client_;

    httplib::Client& get_http_client() const;
    httplib::Client& get_s3_client() const;
    std::string make_url(const std::string& path) const;
    std::string make_s3_url(const std::string& path) const;
    void init_clients();
};

} // namespace internetarchive
