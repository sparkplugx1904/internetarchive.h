#pragma once
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include <httplib.h>

using json = nlohmann::json;

namespace internetarchive {

// Forward decl
class ArchiveSession;

// Prepare metadata for IA-S3 headers
json prepare_metadata(const json& metadata,
                      const json& source_metadata = {},
                      bool append = false,
                      bool append_list = false,
                      bool insert = false);

// JSON Patch preparation
json prepare_patch(const json& metadata,
                   const json& source_metadata,
                   bool append = false,
                   const json& expect = {},
                   bool append_list = false,
                   bool insert = false);

json prepare_target_patch(const json& metadata,
                          const json& source_metadata,
                          bool append,
                          const std::string& target,
                          bool append_list = false,
                          bool insert = false,
                          const json& expect = {});

json prepare_files_patch(const json& metadata,
                         const json& files_metadata,
                         const std::string& target,
                         bool append,
                         bool append_list = false,
                         bool insert = false,
                         const json& expect = {});

// S3Request - prepares IA-S3 upload request with metadata headers
class S3Request {
public:
    S3Request(const std::string& method,
              const std::string& url,
              const httplib::Headers& headers,
              const std::string& data = "",
              const json& metadata = {},
              const json& file_metadata = {},
              bool queue_derive = true,
              const std::string& access_key = "",
              const std::string& secret_key = "");

    httplib::Headers prepare_headers() const;

    std::string method;
    std::string url;
    httplib::Headers headers;
    std::string data;
    json metadata;
    json file_metadata;
    bool queue_derive;
    std::string access_key;
    std::string secret_key;
};

// MetadataRequest - prepares Metadata API write request with JSON Patch
class MetadataRequest {
public:
    MetadataRequest(const std::string& method,
                    const std::string& url,
                    const json& metadata,
                    const httplib::Headers& headers,
                    const json& source_metadata = {},
                    const std::string& target = "",
                    int priority = 0,
                    const std::string& access_key = "",
                    const std::string& secret_key = "",
                    bool append = false,
                    const json& expect = {},
                    bool append_list = false,
                    bool insert = false,
                    bool reduced_priority = false);

    std::pair<std::string, httplib::Headers> prepare() const;

    std::string method;
    std::string url;
    json metadata;
    httplib::Headers headers;
    json source_metadata;
    std::string target;
    int priority;
    std::string access_key;
    std::string secret_key;
    bool append;
    json expect;
    bool append_list;
    bool insert;
    bool reduced_priority;
};

} // namespace internetarchive
