#include "internetarchive/api.h"
#include "internetarchive/session.h"
#include "internetarchive/item.h"
#include "internetarchive/files.h"
#include "internetarchive/search.h"
#include "internetarchive/catalog.h"
#include "internetarchive/config.h"
#include "internetarchive/auth.h"

namespace internetarchive {

static ArchiveSession& get_default_session(const json& config = {},
                                            const std::string& config_file = "",
                                            bool debug = false) {
    static ArchiveSession default_session(config, config_file, debug);
    return default_session;
}

ArchiveSession get_session(const json& config,
                           const std::string& config_file,
                           bool debug) {
    return ArchiveSession(config, config_file, debug);
}

Item get_item(const std::string& identifier,
              const json& config,
              const std::string& config_file,
              ArchiveSession* archive_session,
              bool debug,
              const json& http_adapter_kwargs,
              const json& request_kwargs) {
    (void)http_adapter_kwargs;
    if (archive_session) {
        return archive_session->get_item(identifier, request_kwargs);
    }
    auto& session = get_default_session(config, config_file, debug);
    return session.get_item(identifier, request_kwargs);
}

std::vector<File> get_files(const std::string& identifier,
                             const std::vector<File>& files,
                             const std::vector<std::string>& formats,
                             const std::string& glob_pattern,
                             const std::string& exclude_pattern,
                             bool on_the_fly,
                             const json& config,
                             const std::string& config_file,
                             ArchiveSession* archive_session,
                             bool debug) {
    std::vector<std::string> file_names;
    for (auto& f : files) {
        file_names.push_back(f.name);
    }
    if (archive_session) {
        Item item = archive_session->get_item(identifier);
        if (!item.exists) return {};
        return item.get_files(file_names, formats, glob_pattern, exclude_pattern, on_the_fly);
    }
    auto& session = get_default_session(config, config_file, debug);
    Item item = session.get_item(identifier);
    if (!item.exists) return {};
    return item.get_files(file_names, formats, glob_pattern, exclude_pattern, on_the_fly);
}

Search search_items(const std::string& query,
                    const std::vector<std::string>& fields,
                    const std::vector<std::string>& sorts,
                    const json& params,
                    bool full_text_search,
                    bool dsl_fts,
                    ArchiveSession* archive_session,
                    const json& config,
                    const std::string& config_file,
                    const json& request_kwargs,
                    int max_retries) {
    if (archive_session) {
        return archive_session->search_items(query, fields, sorts, params,
                                             full_text_search, dsl_fts,
                                             request_kwargs, max_retries);
    }
    auto& session = get_default_session(config, config_file);
    return session.search_items(query, fields, sorts, params,
                                 full_text_search, dsl_fts,
                                 request_kwargs, max_retries);
}

httplib::Result modify_metadata(
    const std::string& identifier,
    const json& metadata,
    const std::string& target,
    bool append,
    bool append_list,
    int priority,
    const std::string& access_key,
    const std::string& secret_key,
    bool debug,
    const json& request_kwargs,
    const json& config,
    const std::string& config_file,
    ArchiveSession* archive_session) {
    (void)request_kwargs;
    if (archive_session) {
        Item item = archive_session->get_item(identifier);
        if (!item.exists) return httplib::Result{};
        return item.modify_metadata(metadata, target, append, json::object(),
                                     append_list, false, priority,
                                     access_key, secret_key, debug);
    }
    auto& session = get_default_session(config, config_file, debug);
    Item item = session.get_item(identifier);
    if (!item.exists) return httplib::Result{};
    return item.modify_metadata(metadata, target, append, json::object(),
                                 append_list, false, priority,
                                 access_key, secret_key, debug);
}

std::vector<int> upload(
    const std::string& identifier,
    const std::vector<std::string>& files,
    const json& metadata,
    const httplib::Headers& headers,
    const std::string& access_key,
    const std::string& secret_key,
    bool queue_derive,
    bool verbose,
    bool verify,
    bool checksum,
    bool delete_after,
    int retries,
    int retries_sleep,
    bool debug,
    bool validate_identifier,
    const json& request_kwargs,
    const json& config,
    const std::string& config_file,
    ArchiveSession* archive_session) {
    (void)retries_sleep; (void)request_kwargs;
    if (archive_session) {
        Item item = archive_session->get_item(identifier);
        if (!item.exists) return {};
        return item.upload(files, metadata, headers, access_key, secret_key,
                            queue_derive, verbose, verify, checksum,
                            delete_after, retries, debug, validate_identifier);
    }
    auto& session = get_default_session(config, config_file, debug);
    Item item = session.get_item(identifier);
    if (!item.exists) return {};
    return item.upload(files, metadata, headers, access_key, secret_key,
                        queue_derive, verbose, verify, checksum,
                        delete_after, retries, debug, validate_identifier);
}

std::vector<int> download(
    const std::string& identifier,
    const std::vector<std::string>& files,
    const std::vector<std::string>& formats,
    const std::string& glob_pattern,
    bool dry_run,
    bool verbose,
    bool ignore_existing,
    bool checksum,
    bool checksum_archive,
    const std::string& destdir,
    bool no_directory,
    int retries,
    bool ignore_errors,
    bool on_the_fly,
    bool return_responses,
    bool no_change_timestamp,
    bool count_views,
    const json& config,
    const std::string& config_file,
    ArchiveSession* archive_session) {
    (void)return_responses; (void)no_change_timestamp;
    if (archive_session) {
        Item item = archive_session->get_item(identifier);
        if (!item.exists) return {};
        return item.download(files, formats, glob_pattern, "", dry_run, verbose,
                              ignore_existing, checksum, checksum_archive, destdir,
                              no_directory, retries, ignore_errors, on_the_fly,
                              count_views);
    }
    auto& session = get_default_session(config, config_file);
    Item item = session.get_item(identifier);
    if (!item.exists) return {};
    return item.download(files, formats, glob_pattern, "", dry_run, verbose,
                          ignore_existing, checksum, checksum_archive, destdir,
                          no_directory, retries, ignore_errors, on_the_fly,
                          count_views);
}

std::vector<int> delete_files(
    const std::string& identifier,
    const std::vector<std::string>& files,
    const std::vector<std::string>& formats,
    const std::string& glob_pattern,
    bool cascade_delete,
    const std::string& access_key,
    const std::string& secret_key,
    bool verbose,
    bool debug,
    const json& config,
    const std::string& config_file,
    ArchiveSession* archive_session) {
    if (archive_session) {
        Item item = archive_session->get_item(identifier);
        if (!item.exists) return {};
        auto targets = item.get_files(files, formats, glob_pattern);
        std::vector<int> results;
        for (auto& f : targets) {
            auto res = f.delete_file(cascade_delete, access_key, secret_key, verbose, debug);
            results.push_back(res ? res->status : -1);
        }
        return results;
    }
    auto& session = get_default_session(config, config_file, debug);
    Item item = session.get_item(identifier);
    if (!item.exists) return {};
    auto targets = item.get_files(files, formats, glob_pattern);
    std::vector<int> results;
    for (auto& f : targets) {
        auto res = f.delete_file(cascade_delete, access_key, secret_key, verbose, debug);
        results.push_back(res ? res->status : -1);
    }
    return results;
}

std::set<CatalogTask> get_tasks(const std::string& identifier,
                                 const json& params,
                                 const json& config,
                                 const std::string& config_file,
                                 ArchiveSession* archive_session,
                                 const json& request_kwargs) {
    if (archive_session) {
        return archive_session->get_tasks(identifier, params, request_kwargs);
    }
    auto& session = get_default_session(config, config_file);
    return session.get_tasks(identifier, params, request_kwargs);
}

std::string configure(const std::string& username,
                      const std::string& password,
                      const std::string& config_file,
                      const std::string& host) {
    json auth_config = get_auth_config(username, password, host);
    return write_config_file(auth_config, config_file);
}

std::string get_username(const std::string& access_key,
                          const std::string& secret_key) {
    std::string url = "https://archive.org/services/user.php";
    httplib::Client cli(url);
    httplib::Headers h;
    if (!access_key.empty() && !secret_key.empty()) {
        S3Auth auth(access_key, secret_key);
        h = auth.apply(h);
    }
    httplib::Params params = {{"op", "whoami"}};
    auto res = cli.Get("/services/user.php", params, h);
    if (res && res->status == 200) {
        return res->body;
    }
    return "{}";
}

json get_user_info(const std::string& access_key,
                    const std::string& secret_key) {
    std::string body = get_username(access_key, secret_key);
    auto j = json::parse(body, nullptr, false);
    if (j.is_discarded()) return json::object();
    return j;
}

} // namespace internetarchive
