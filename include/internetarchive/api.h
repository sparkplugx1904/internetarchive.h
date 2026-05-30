#pragma once
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include <httplib.h>

using json = nlohmann::json;

namespace internetarchive {

class ArchiveSession;
class Item;
class File;
class Search;
struct CatalogTask;

// Session
ArchiveSession get_session(const json& config = {},
                           const std::string& config_file = "",
                           bool debug = false);

// Item
Item get_item(const std::string& identifier,
              const json& config = {},
              const std::string& config_file = "",
              ArchiveSession* archive_session = nullptr,
              bool debug = false,
              const json& http_adapter_kwargs = {},
              const json& request_kwargs = {});

// Files
std::vector<File> get_files(const std::string& identifier,
                             const std::vector<File>& files = {},
                             const std::vector<std::string>& formats = {},
                             const std::string& glob_pattern = "",
                             const std::string& exclude_pattern = "",
                             bool on_the_fly = false,
                             const json& config = {},
                             const std::string& config_file = "",
                             ArchiveSession* archive_session = nullptr,
                             bool debug = false);

// Search
Search search_items(const std::string& query,
                    const std::vector<std::string>& fields = {},
                    const std::vector<std::string>& sorts = {},
                    const json& params = {},
                    bool full_text_search = false,
                    bool dsl_fts = false,
                    ArchiveSession* archive_session = nullptr,
                    const json& config = {},
                    const std::string& config_file = "",
                    const json& request_kwargs = {},
                    int max_retries = 5);

// Metadata
httplib::Result modify_metadata(
    const std::string& identifier,
    const json& metadata,
    const std::string& target = "",
    bool append = false,
    bool append_list = false,
    int priority = 0,
    const std::string& access_key = "",
    const std::string& secret_key = "",
    bool debug = false,
    const json& request_kwargs = {},
    const json& config = {},
    const std::string& config_file = "",
    ArchiveSession* archive_session = nullptr);

// Upload
std::vector<int> upload(
    const std::string& identifier,
    const std::vector<std::string>& files,
    const json& metadata = {},
    const httplib::Headers& headers = {},
    const std::string& access_key = "",
    const std::string& secret_key = "",
    bool queue_derive = true,
    bool verbose = false,
    bool verify = false,
    bool checksum = false,
    bool delete_after = false,
    int retries = 0,
    int retries_sleep = 30,
    bool debug = false,
    bool validate_identifier = false,
    const json& request_kwargs = {},
    const json& config = {},
    const std::string& config_file = "",
    ArchiveSession* archive_session = nullptr);

// Download
std::vector<int> download(
    const std::string& identifier,
    const std::vector<std::string>& files = {},
    const std::vector<std::string>& formats = {},
    const std::string& glob_pattern = "",
    bool dry_run = false,
    bool verbose = false,
    bool ignore_existing = false,
    bool checksum = false,
    bool checksum_archive = false,
    const std::string& destdir = "",
    bool no_directory = false,
    int retries = 2,
    bool ignore_errors = false,
    bool on_the_fly = false,
    bool return_responses = false,
    bool no_change_timestamp = false,
    bool count_views = false,
    const json& config = {},
    const std::string& config_file = "",
    ArchiveSession* archive_session = nullptr);

// Delete
std::vector<int> delete_files(
    const std::string& identifier,
    const std::vector<std::string>& files = {},
    const std::vector<std::string>& formats = {},
    const std::string& glob_pattern = "",
    bool cascade_delete = false,
    const std::string& access_key = "",
    const std::string& secret_key = "",
    bool verbose = false,
    bool debug = false,
    const json& config = {},
    const std::string& config_file = "",
    ArchiveSession* archive_session = nullptr);

// Tasks
std::set<CatalogTask> get_tasks(const std::string& identifier = "",
                                 const json& params = {},
                                 const json& config = {},
                                 const std::string& config_file = "",
                                 ArchiveSession* archive_session = nullptr,
                                 const json& request_kwargs = {});

// Configure
std::string configure(const std::string& username = "",
                      const std::string& password = "",
                      const std::string& config_file = "",
                      const std::string& host = "archive.org");

// User info
std::string get_username(const std::string& access_key,
                          const std::string& secret_key);

json get_user_info(const std::string& access_key,
                   const std::string& secret_key);

} // namespace internetarchive
