#include "internetarchive/session.h"
#include "internetarchive/auth.h"
#include "internetarchive/config.h"
#include "internetarchive/item.h"
#include "internetarchive/search.h"
#include "internetarchive/catalog.h"
#include "internetarchive/utils.h"
#include "internetarchive/exceptions.h"
#include "internetarchive/internetarchive.h"

#include <algorithm>
#include <sstream>
#include <fstream>
#include <thread>
#include <chrono>
#include <regex>
#include <cctype>

namespace internetarchive {

static bool is_valid_dns_host(const std::string& value) {
    if (value.empty() || value.size() > 253) return false;

    size_t label_length = 0;
    bool label_starts_with_hyphen = false;
    char previous = '\0';

    for (unsigned char ch : value) {
        if (ch == '.') {
            if (label_length == 0 || label_starts_with_hyphen || previous == '-') {
                return false;
            }
            label_length = 0;
            label_starts_with_hyphen = false;
        } else if (std::isalnum(ch) || ch == '-') {
            if (label_length == 0) label_starts_with_hyphen = ch == '-';
            if (++label_length > 63) return false;
        } else {
            return false;
        }
        previous = static_cast<char>(ch);
    }

    return label_length > 0 && !label_starts_with_hyphen && previous != '-';
}

static httplib::Headers merge_headers(const httplib::Headers& base,
                                       const httplib::Headers& extra) {
    httplib::Headers result = base;
    for (auto& [k, v] : extra) {
        // For multimap, we need to remove existing entries first
        auto range = result.equal_range(k);
        bool found = false;
        for (auto it = range.first; it != range.second; ) {
            if (it->second == v) { found = true; break; }
            ++it;
        }
        if (!found) {
            result.emplace(k, v);
        }
    }
    return result;
}

ArchiveSession::ArchiveSession(const json& config,
                               const std::string& config_file,
                               bool debug) {
    this->config = get_config(config, config_file);

    secure = this->config.contains("general") && this->config["general"].contains("secure")
        ? this->config["general"]["secure"].get<bool>()
        : true;

    host = this->config.contains("general") && this->config["general"].contains("host")
             && this->config["general"]["host"].is_string()
        ? this->config["general"]["host"].get<std::string>()
        : "archive.org";

    std::transform(host.begin(), host.end(), host.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });

    constexpr char archive_suffix[] = ".archive.org";
    const std::string suffix(archive_suffix);
    const bool is_archive_host =
        host == "archive.org" ||
        (host.size() > suffix.size() &&
         host.compare(host.size() - suffix.size(), suffix.size(), suffix) == 0);

    if (!is_archive_host) {
        if (host.find("archive.org") != std::string::npos) {
            throw std::invalid_argument("Host must be archive.org or a subdomain of archive.org.");
        }
        host += ".archive.org";
    }
    if (!is_valid_dns_host(host)) {
        throw std::invalid_argument("Invalid Internet Archive host.");
    }

    protocol = secure ? "https:" : "http:";

    // Cookies
    if (this->config.contains("cookies") && this->config["cookies"].contains("logged-in-user")
        && this->config["cookies"]["logged-in-user"].is_string()) {
        std::string val = this->config["cookies"]["logged-in-user"].get<std::string>();
        auto semi = val.find(';');
        if (semi != std::string::npos) {
            val = val.substr(0, semi);
        }
        user_email = val;
    }

    // S3 keys
    access_key = this->config.contains("s3") && this->config["s3"].contains("access")
        && this->config["s3"]["access"].is_string()
        ? this->config["s3"]["access"].get<std::string>() : "";
    secret_key = this->config.contains("s3") && this->config["s3"].contains("secret")
        && this->config["s3"]["secret"].is_string()
        ? this->config["s3"]["secret"].get<std::string>() : "";

    if (!secure && (!access_key.empty() || !secret_key.empty())) {
        throw std::invalid_argument("S3 credentials cannot be used with an insecure connection.");
    }

    // User-Agent
    user_agent = generate_user_agent(access_key);
    if (this->config.contains("general") && this->config["general"].contains("user_agent_suffix")
        && this->config["general"]["user_agent_suffix"].is_string()) {
        user_agent += " " + this->config["general"]["user_agent_suffix"].get<std::string>();
    }

    // Setup headers
    headers = {};
    headers.emplace("User-Agent", user_agent);

    init_clients();
}

std::string ArchiveSession::generate_user_agent(const std::string& access_key,
                                                 const std::string& suffix) {
    std::string ua = "internetarchive/" INTERNETARCHIVE_VERSION " (";
#ifdef _WIN32
    ua += "Windows";
#elif __APPLE__
    ua += "Darwin";
#elif __linux__
    ua += "Linux";
#else
    ua += "Unknown";
#endif
    ua += "; N; en; " + (access_key.empty() ? std::string("NONE") : access_key) + ") C++/17";

    if (!suffix.empty()) {
        ua += " " + suffix;
    }
    return ua;
}

void ArchiveSession::init_clients() {
    std::string base = protocol + "//" + host;
    http_client_ = std::make_unique<httplib::Client>(base);
    http_client_->set_default_headers(headers);
    http_client_->set_connection_timeout(12);
    http_client_->set_read_timeout(300);

    std::string s3_base = protocol + "//s3.us.archive.org";
    s3_client_ = std::make_unique<httplib::Client>(s3_base);
    s3_client_->set_default_headers(headers);
    s3_client_->set_connection_timeout(12);
}

httplib::Client& ArchiveSession::get_http_client() const {
    if (!http_client_) {
        const_cast<ArchiveSession*>(this)->init_clients();
    }
    return *http_client_;
}

httplib::Client& ArchiveSession::get_s3_client() const {
    if (!s3_client_) {
        const_cast<ArchiveSession*>(this)->init_clients();
    }
    return *s3_client_;
}

httplib::Result ArchiveSession::get(const std::string& path,
                                     const httplib::Params& params,
                                     const httplib::Headers& extra_headers) const {
    auto& cli = get_http_client();
    auto all_headers = merge_headers(headers, extra_headers);

    if (!access_key.empty() && !secret_key.empty()) {
        S3Auth auth(access_key, secret_key);
        all_headers = auth.apply(all_headers);
    }

    return cli.Get(path.c_str(), params, all_headers);
}

httplib::Result ArchiveSession::post(const std::string& path,
                                       const httplib::Params& params,
                                       const std::string& body,
                                       const httplib::Headers& extra_headers,
                                       const std::string& content_type) const {
    auto& cli = get_http_client();
    auto all_headers = merge_headers(headers, extra_headers);

    if (!access_key.empty() && !secret_key.empty()) {
        S3Auth auth(access_key, secret_key);
        all_headers = auth.apply(all_headers);
    }

    std::string full_path = path;
    if (!params.empty()) {
        full_path = httplib::append_query_params(path, params);
    }

    if (content_type.empty()) {
        return cli.Post(full_path.c_str(), all_headers, body, "application/x-www-form-urlencoded");
    }
    return cli.Post(full_path.c_str(), all_headers, body, content_type.c_str());
}

httplib::Result ArchiveSession::put(const std::string& path,
                                      const httplib::Params& params,
                                      const std::string& body,
                                      const httplib::Headers& extra_headers) const {
    httplib::Client& cli = get_http_client();

    auto all_headers = merge_headers(headers, extra_headers);
    if (!access_key.empty() && !secret_key.empty()) {
        S3Auth auth(access_key, secret_key);
        all_headers = auth.apply(all_headers);
    }

    std::string full_path = path;
    if (!params.empty()) {
        full_path = httplib::append_query_params(path, params);
    }

    return cli.Put(full_path.c_str(), all_headers, body, "application/x-www-form-urlencoded");
}

httplib::Result ArchiveSession::del(const std::string& path,
                                     const httplib::Params& params,
                                     const httplib::Headers& extra_headers) const {
    auto& cli = get_http_client();
    auto all_headers = merge_headers(headers, extra_headers);

    // Build URL with query params
    std::string full_path = path;
    if (!params.empty()) {
        full_path += "?";
        for (auto& [k, v] : params) {
            if (full_path.back() != '?') full_path += "&";
            full_path += k + "=" + httplib::detail::encode_url(v);
        }
    }

    if (!access_key.empty() && !secret_key.empty()) {
        S3Auth auth(access_key, secret_key);
        all_headers = auth.apply(all_headers);
    }

    return cli.Delete(full_path.c_str(), all_headers, "", "application/x-www-form-urlencoded");
}

Item ArchiveSession::get_item(const std::string& identifier,
                               const json& item_metadata,
                               const json& request_kwargs) const {
    json metadata = item_metadata;
    if (metadata.is_null()) {
        metadata = get_metadata(identifier, request_kwargs);
    }

    std::string mediatype;
    if (metadata.contains("metadata") && metadata["metadata"].is_object()
        && metadata["metadata"].contains("mediatype")
        && metadata["metadata"]["mediatype"].is_string()) {
        mediatype = metadata["metadata"]["mediatype"].get<std::string>();
    }

    (void)mediatype;
    return Item(*const_cast<ArchiveSession*>(this), identifier, metadata);
}

json ArchiveSession::get_metadata(const std::string& identifier,
                                   const json& request_kwargs) const {
    std::string path = "/metadata/" + identifier;
    auto res = get(path, {}, {});

    if (!res) {
        throw std::runtime_error("Error retrieving metadata from /metadata/" + identifier + ", " +
                                 httplib::to_string(res.error()));
    }
    if (res->status != 200) {
        throw std::runtime_error("Error retrieving metadata from /metadata/" + identifier +
                                 ", status: " + std::to_string(res->status));
    }

    json j = json::parse(res->body, nullptr, false);
    if (j.is_discarded()) {
        throw std::runtime_error("Invalid JSON response from metadata API");
    }
    return j;
}

Search ArchiveSession::search_items(const std::string& query,
                                     const std::vector<std::string>& fields,
                                     const std::vector<std::string>& sorts,
                                     const json& params,
                                     bool full_text_search,
                                     bool dsl_fts,
                                     const json& request_kwargs,
                                     int max_retries) const {
    return Search(*const_cast<ArchiveSession*>(this), query, fields, sorts,
                  params, full_text_search, dsl_fts, request_kwargs, max_retries);
}

std::set<CatalogTask> ArchiveSession::get_tasks(const std::string& identifier,
                                                  const json& params,
                                                  const json& request_kwargs) const {
    Catalog catalog(*const_cast<ArchiveSession*>(this), request_kwargs);
    auto tasks = catalog.get_tasks(identifier, params);
    return std::set<CatalogTask>(tasks.begin(), tasks.end());
}

std::vector<CatalogTask> ArchiveSession::get_tasks_list(const std::string& identifier,
                                                          const json& params,
                                                          const json& request_kwargs) const {
    Catalog catalog(*const_cast<ArchiveSession*>(this), request_kwargs);
    return catalog.get_tasks(identifier, params);
}

httplib::Result ArchiveSession::submit_task(const std::string& identifier,
                                             const std::string& cmd,
                                             const std::string& comment,
                                             int priority,
                                             const json& data,
                                             const httplib::Headers& headers,
                                             bool reduced_priority,
                                             const json& request_kwargs) const {
    httplib::Headers h = headers;
    if (reduced_priority) {
        h.emplace("X-Accept-Reduced-Priority", "1");
    }
    Catalog catalog(*const_cast<ArchiveSession*>(this), request_kwargs);
    return catalog.submit_task(identifier, cmd, comment, priority, data, h);
}

json ArchiveSession::get_tasks_summary(const std::string& identifier,
                                        const json& params,
                                        const json& request_kwargs) const {
    Catalog catalog(*const_cast<ArchiveSession*>(this), request_kwargs);
    return catalog.get_summary(identifier, params);
}

bool ArchiveSession::s3_is_overloaded(const std::string& identifier,
                                       const std::string& access_key,
                                       const json& request_kwargs) const {
    httplib::Params params;
    params.emplace("check_limit", "1");
    if (!access_key.empty()) {
        params.emplace("accesskey", access_key);
    }
    if (!identifier.empty()) {
        params.emplace("bucket", identifier);
    }

    auto& cli = get_s3_client();
    auto res = cli.Get("/", params, headers);

    if (!res) return true;
    json j = json::parse(res->body, nullptr, false);
    if (j.is_discarded()) return true;
    return j.value("over_limit", 0) != 0;
}

ArchiveSession::ConnectionInfo ArchiveSession::get_connection_info() const {
    return ConnectionInfo{};
}

std::string ArchiveSession::whoami() const {
    bool has_access = !access_key.empty() && !secret_key.empty();

    httplib::Client cli("https://archive.org");
    httplib::Headers h;

    if (has_access) {
        S3Auth auth(access_key, secret_key);
        h = auth.apply(h);
    }

    httplib::Params params = {{"op", "whoami"}};
    auto res = cli.Get("/services/user.php", params, h);

    if (!res || res->status != 200) {
        return "{}";
    }
    return res->body;
}

} // namespace internetarchive
