#include "internetarchive/files.h"
#include "internetarchive/item.h"
#include "internetarchive/session.h"
#include "internetarchive/auth.h"
#include "internetarchive/iarequest.h"
#include "internetarchive/exceptions.h"
#include "internetarchive/utils.h"

#include <fstream>
#include <filesystem>
#include <chrono>
#include <thread>
#include <algorithm>
#include <regex>

namespace fs = std::filesystem;

namespace internetarchive {

File::File(Item& item, const std::string& name, const json& md) {
    this->item = &item;
    this->session_ = item.session;
    this->name = name;

    // Strip leading slashes
    while (!this->name.empty() && this->name.front() == '/') {
        this->name.erase(0, 1);
    }

    this->identifier = item.identifier;

    // Find file metadata from item's files list
    json file_metadata = md;
    if (file_metadata.is_null() || file_metadata.empty()) {
        for (auto& f : item.files_list) {
            if (f.contains("name") && f["name"].get<std::string>() == name) {
                file_metadata = f;
                break;
            }
        }
    }

    // Parse file metadata
    if (!file_metadata.is_null() && !file_metadata.empty()) {
        exists = true;
        metadata = file_metadata;

        if (file_metadata.contains("size"))
            size = file_metadata["size"].is_number() ? (int64_t)file_metadata["size"] : 0;
        if (file_metadata.contains("source"))
            source = file_metadata["source"].get<std::string>();
        if (file_metadata.contains("format"))
            format = file_metadata["format"].get<std::string>();
        if (file_metadata.contains("md5"))
            md5 = file_metadata["md5"].get<std::string>();
        if (file_metadata.contains("sha1"))
            sha1 = file_metadata["sha1"].get<std::string>();
        if (file_metadata.contains("crc32"))
            crc32 = file_metadata["crc32"].get<std::string>();
        if (file_metadata.contains("mtime"))
            mtime = file_metadata["mtime"].is_number() ? file_metadata["mtime"].get<double>() : 0;
        if (file_metadata.contains("otf"))
            is_otf = file_metadata["otf"].get<bool>();
    }

    // Build URL
    std::string proto = session_ ? session_->protocol : "https:";
    std::string ia_host = session_ ? session_->host : "archive.org";
    url = proto + "//" + ia_host + "/download/" + identifier + "/" + url_encode(name);
}

httplib::Result File::download(const std::string& file_path,
                                bool verbose,
                                bool ignore_existing,
                                bool checksum,
                                bool checksum_archive,
                                const std::string& destdir,
                                int retries,
                                bool ignore_errors,
                                bool return_responses,
                                bool no_change_timestamp,
                                const json& params,
                                bool count_views,
                                const std::string& source_filter,
                                const std::string& exclude_source,
                                ProgressCallback progress_cb) const {
    if (!session_) return httplib::Result{};

    fs::path output_path = file_path.empty() ? fs::path(name) : fs::path(file_path);
    if (file_path.empty() || !destdir.empty()) {
        if (output_path.has_root_path()) {
            throw std::invalid_argument("Download path must be relative.");
        }
        output_path = output_path.lexically_normal();
        for (const auto& component : output_path) {
            if (component == "..") {
                throw std::invalid_argument("Download path cannot escape its destination directory.");
            }
        }
        if (output_path.empty() || output_path == ".") {
            throw std::invalid_argument("Download path must name a file.");
        }
    }
    if (!destdir.empty()) {
        output_path = (fs::path(destdir) / output_path).lexically_normal();
    }
    const std::string local_path = output_path.string();

    // Check if file exists
    if (!return_responses && fs::exists(local_path)) {
        if (ignore_existing) {
            return httplib::Result{};
        }
        if (checksum || checksum_archive) {
            std::ifstream f(local_path, std::ios::binary);
            if (f.is_open()) {
                std::string local_md5 = get_md5(f);
                if (local_md5 == md5) {
                    return httplib::Result{};
                }
            }
        }
    }

    // Build query params
    std::string query_string;
    bool has_cnt = false;
    for (auto& [k, v] : params.items()) {
        if (!query_string.empty()) query_string += "&";
        query_string += k + "=" + url_encode(v.get<std::string>());
        if (k == "cnt") has_cnt = true;
    }
    if (!count_views && !has_cnt) {
        if (!query_string.empty()) query_string += "&";
        query_string += "cnt=0";
    }

    std::string full_url = url;
    if (!query_string.empty()) {
        full_url += "?" + query_string;
    }

    // Create HTTP client
    httplib::Headers h;
    if (session_->access_key.empty() || session_->secret_key.empty()) {
        // No auth needed for downloads
    }

    std::string host_url = session_->protocol + "//" + session_->host;
    httplib::Client cli(host_url);
    cli.set_connection_timeout(12);
    cli.set_read_timeout(60);

    int retries_left = retries;
    httplib::Result result;

    while (retries_left >= 0) {
        // Extract path from URL
        std::string path = "/download/" + identifier + "/" + url_encode(name);
        httplib::Params query_params;
        if (!count_views) {
            if (!params.contains("cnt")) {
                query_params.emplace("cnt", "0");
            }
        }
        for (auto& [k, v] : params.items()) {
            query_params.emplace(k, v.get<std::string>());
        }

        auto res = cli.Get(path.c_str(), query_params, h);
        if (res && res->status == 200) {
            if (return_responses) {
                return res;
            }

            // Ensure parent directory exists
            auto parent = fs::path(local_path).parent_path();
            if (!parent.empty()) {
                fs::create_directories(parent);
            }

            // Write to file
            std::ofstream out(local_path, std::ios::binary);
            if (!out.is_open()) {
                throw std::runtime_error("Cannot open file for writing: " + local_path);
            }

            int64_t total = 0;
            try {
                total = std::stoll(res->get_header_value("Content-Length"));
            } catch (...) {}

            int64_t downloaded = 0;
            const auto& body = res->body;
            out.write(body.data(), body.size());
            downloaded += body.size();

            if (progress_cb) {
                progress_cb(downloaded, total);
            }

            return res;
        }

        if (!res) {
            if (retries_left > 0) {
                std::this_thread::sleep_for(std::chrono::seconds(3));
                retries_left--;
                continue;
            }
            if (ignore_errors) return httplib::Result{};
            throw std::runtime_error("Download failed for " + local_path);
        }

        if (res->status >= 400) {
            if (retries_left > 0) {
                std::this_thread::sleep_for(std::chrono::seconds(3));
                retries_left--;
                continue;
            }
            if (ignore_errors) return httplib::Result{};
            throw std::runtime_error("Download failed for " + local_path +
                                     ", status: " + std::to_string(res->status));
        }

        return res;
    }

    return result;
}

httplib::Result File::delete_file(bool cascade_delete,
                                   const std::string& access_key,
                                   const std::string& secret_key,
                                   bool verbose,
                                   bool debug,
                                   int retries,
                                   const httplib::Headers& headers) const {
    if (!session_) return httplib::Result{};

    std::string ak = access_key.empty() ? session_->access_key : access_key;
    std::string sk = secret_key.empty() ? session_->secret_key : secret_key;

    std::string s3_url = session_->protocol + "//s3.us.archive.org";
    httplib::Client cli(s3_url);
    cli.set_connection_timeout(12);

    httplib::Headers h = headers;
    h.emplace("x-archive-cascade-delete", cascade_delete ? "1" : "0");

    S3Auth auth(ak, sk);
    h = auth.apply(h);

    std::string path = "/" + identifier + "/" + url_encode(name);

    if (verbose) {
        // Print to stderr
        std::cerr << " deleting: " << name;
        if (cascade_delete) std::cerr << " and all derivative files.";
        std::cerr << std::endl;
    }

    auto res = cli.Delete(path.c_str(), h);
    return res;
}

} // namespace internetarchive
