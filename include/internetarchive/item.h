#pragma once
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <nlohmann/json.hpp>
#include <httplib.h>
#include "utils.h"

using json = nlohmann::json;

namespace internetarchive {

class ArchiveSession;
class File;
struct CatalogTask;

class Item {
public:
    Item() = default;
    Item(ArchiveSession& session, const std::string& identifier,
         const json& item_metadata = {});

    void refresh(const json& item_metadata = {});
    bool identifier_available() const;

    std::vector<File> get_files(const std::vector<std::string>& files = {},
                                 const std::vector<std::string>& formats = {},
                                 const std::string& glob_pattern = "",
                                 const std::string& exclude_pattern = "",
                                 bool on_the_fly = false) const;

    File get_file(const std::string& file_name,
                  const json& file_metadata = {}) const;

    // Download returns list of status codes (200=success, -1=error)
    std::vector<int> download(
        const std::vector<std::string>& files = {},
        const std::vector<std::string>& formats = {},
        const std::string& glob_pattern = "",
        const std::string& exclude_pattern = "",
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
        bool count_views = false,
        ProgressCallback progress_cb = nullptr) const;

    // Upload returns list of status codes
    std::vector<int> upload(
        const std::vector<std::string>& file_paths,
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
        bool debug = false,
        bool validate_identifier = false,
        ProgressCallback progress_cb = nullptr) const;

    // Upload single file, returns status code
    int upload_file(
        const std::string& file_path,
        const std::string& key = "",
        const json& metadata = {},
        const json& file_metadata = {},
        const httplib::Headers& headers = {},
        const std::string& access_key = "",
        const std::string& secret_key = "",
        bool queue_derive = false,
        bool verbose = false,
        bool verify = false,
        bool checksum = false,
        bool delete_after = false,
        int retries = 0,
        bool debug = false,
        bool validate_identifier = false,
        ProgressCallback progress_cb = nullptr) const;

    httplib::Result modify_metadata(
        const json& md,
        const std::string& target = "",
        bool append = false,
        const json& expect = {},
        bool append_list = false,
        bool insert = false,
        int priority = 0,
        const std::string& access_key = "",
        const std::string& secret_key = "",
        bool debug = false,
        bool reduced_priority = false,
        bool refresh_after = true) const;

    httplib::Result get_review() const;
    httplib::Result review(const std::string& title, const std::string& body,
                            int stars = 0) const;
    httplib::Result index_review(const std::string& username = "",
                                  const std::string& screenname = "",
                                  const std::string& itemname = "") const;
    httplib::Result noindex_review(const std::string& username = "",
                                    const std::string& screenname = "",
                                    const std::string& itemname = "") const;
    httplib::Result delete_review(const std::string& username = "",
                                   const std::string& screenname = "",
                                   const std::string& itemname = "") const;

    json get_task_summary(const json& params = {},
                          const json& request_kwargs = {}) const;
    bool no_tasks_pending(const json& params = {},
                          const json& request_kwargs = {}) const;
    std::vector<CatalogTask> get_all_item_tasks(
        const json& params = {},
        const json& request_kwargs = {}) const;
    std::vector<CatalogTask> get_history(const json& params = {},
                                          const json& request_kwargs = {}) const;
    std::vector<CatalogTask> get_catalog(const json& params = {},
                                          const json& request_kwargs = {}) const;

    httplib::Result derive(int priority = 0,
                            const std::string& remove_derived = "",
                            bool reduced_priority = false,
                            const json& data = {},
                            const httplib::Headers& headers = {}) const;

    httplib::Result fixer(const std::vector<std::string>& ops = {"noop"},
                           int priority = 0,
                           bool reduced_priority = false,
                           const json& data = {},
                           const httplib::Headers& headers = {}) const;

    httplib::Result undark(const std::string& comment,
                            int priority = 0,
                            bool reduced_priority = false,
                            const json& data = {}) const;

    httplib::Result dark(const std::string& comment,
                          int priority = 0,
                          const json& data = {},
                          bool reduced_priority = false) const;

    httplib::Result get_flags() const;
    httplib::Result add_flag(const std::string& category,
                              const std::string& user = "") const;
    httplib::Result delete_flag(const std::string& category,
                                 const std::string& user = "") const;

    httplib::Result remove_from_simplelist(const std::string& parent,
                                            const std::string& list_name) const;

    class URLs {
    public:
        URLs() = default;
        URLs(Item* item);
        std::string details, metadata, download, history, edit, editxml, manage;
        std::string about, collection;
    };
    URLs urls;
    std::string wikilink;

    ArchiveSession* session = nullptr;
    std::string identifier;
    json item_metadata;
    bool exists = false;
    json metadata;
    std::vector<json> files_list;
    std::string created, d1, d2, dir, server, uniq, updated;
    int files_count = 0;
    int64_t item_size = 0;
    std::vector<json> reviews_list;
    json tasks;
    bool is_dark = false;

private:
    void load(const json& md);
    std::vector<File> filter_files(const json& item_files,
                                    const std::vector<std::string>& files,
                                    const std::vector<std::string>& formats,
                                    const std::string& glob_pattern,
                                    const std::string& exclude_pattern,
                                    bool on_the_fly) const;
};

class Collection : public Item {
public:
    using Item::Item;
};

} // namespace internetarchive
