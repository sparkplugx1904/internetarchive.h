#pragma once
#include <string>
#include <memory>
#include <functional>
#include <nlohmann/json.hpp>
#include <httplib.h>
#include "utils.h"

using json = nlohmann::json;

namespace internetarchive {

class Item;
class ArchiveSession;

class File {
public:
    File() = default;
    File(Item& item, const std::string& name, const json& metadata = {});

    // Download this file
    httplib::Result download(const std::string& file_path = "",
                              bool verbose = false,
                              bool ignore_existing = false,
                              bool checksum = false,
                              bool checksum_archive = false,
                              const std::string& destdir = "",
                              int retries = 2,
                              bool ignore_errors = false,
                              bool return_responses = false,
                              bool no_change_timestamp = false,
                              const json& params = {},
                              bool count_views = false,
                              const std::string& source = "",
                              const std::string& exclude_source = "",
                              ProgressCallback progress_cb = nullptr) const;

    // Delete this file from archive
    httplib::Result delete_file(bool cascade_delete = false,
                                 const std::string& access_key = "",
                                 const std::string& secret_key = "",
                                 bool verbose = false,
                                 bool debug = false,
                                 int retries = 2,
                                 const httplib::Headers& headers = {}) const;

    // Properties
    std::string identifier;
    std::string name;
    std::string url;
    int64_t size = 0;
    std::string source;
    std::string format;
    std::string md5;
    std::string sha1;
    std::string crc32;
    double mtime = 0;
    bool exists = false;
    bool is_otf = false;
    json metadata;

    Item* item = nullptr;

private:
    ArchiveSession* session_ = nullptr;
};

} // namespace internetarchive
