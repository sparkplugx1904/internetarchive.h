#include "internetarchive/item.h"
#include "internetarchive/session.h"
#include "internetarchive/files.h"
#include "internetarchive/catalog.h"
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
#include <sstream>

namespace fs = std::filesystem;

namespace internetarchive {

// ---- Item::URLs ----

Item::URLs::URLs(Item* item) {
    auto proto = item->session ? item->session->protocol : "https:";
    auto host = item->session ? item->session->host : "archive.org";
    std::string base = proto + "//" + host;

    details   = base + "/details/" + item->identifier;
    metadata  = base + "/metadata/" + item->identifier;
    download  = base + "/download/" + item->identifier;
    history   = base + "/history/" + item->identifier;
    edit      = base + "/edit/" + item->identifier;
    editxml   = base + "/editxml/" + item->identifier;
    manage    = base + "/manage/" + item->identifier;

    if (item->metadata.contains("mediatype") &&
        item->metadata["mediatype"].is_string() &&
        item->metadata["mediatype"].get<std::string>() == "collection") {
        about      = details + "&tab=about";
        collection = details + "&tab=collection";
    }
}

// ---- Item ----

Item::Item(ArchiveSession& session, const std::string& identifier,
           const json& item_metadata) {
    this->session = &session;
    this->identifier = identifier;

    try {
        if (item_metadata.is_null()) {
            json md = session.get_metadata(identifier);
            load(md);
        } else {
            load(item_metadata);
        }
    } catch (const std::exception&) {
        exists = false;
        this->metadata = json::object();
        this->item_metadata = json::object();
    }

    urls = URLs(this);

    if (this->metadata.contains("title") && this->metadata["title"].is_string()) {
        wikilink = "* [" + urls.details + " " + this->identifier + "] -- "
                   + this->metadata["title"].get<std::string>();
    }
}

static std::string json_to_string(const json& j, const std::string& def = "") {
    if (j.is_string()) return j.get<std::string>();
    if (j.is_number_integer()) return std::to_string(j.get<int64_t>());
    if (j.is_number_unsigned()) return std::to_string(j.get<uint64_t>());
    if (j.is_number_float()) return std::to_string(j.get<double>());
    if (j.is_boolean()) return j.get<bool>() ? "true" : "false";
    return def;
}

void Item::load(const json& md) {
    item_metadata = md;
    exists = !md.is_null() && !md.empty();

    if (exists) {
        metadata = md.value("metadata", json::object());
        files_list = md.value("files", json::array());
        created = json_to_string(md.value("created", json()));
        d1 = json_to_string(md.value("d1", json()));
        d2 = json_to_string(md.value("d2", json()));
        dir = json_to_string(md.value("dir", json()));
        files_count = md.value("files_count", 0);
        item_size = md.value("item_size", 0);
        reviews_list = md.value("reviews", json::array());
        server = json_to_string(md.value("server", json()));
        uniq = json_to_string(md.value("uniq", json()));
        updated = json_to_string(md.value("updated", json()));
        tasks = md.value("tasks", json::object());
        is_dark = md.value("is_dark", false);
    }

    if (identifier.empty() && metadata.contains("identifier")) {
        identifier = json_to_string(metadata["identifier"]);
    }
}

void Item::refresh(const json& item_metadata) {
    if (!item_metadata.is_null() && !item_metadata.empty()) {
        load(item_metadata);
    } else if (session) {
        json md = session->get_metadata(identifier);
        load(md);
    }
}

bool Item::identifier_available() const {
    if (!session) return false;
    httplib::Client cli(session->protocol + "//" + session->host);
    httplib::Params params = {{"output", "json"}, {"identifier", identifier}};
    auto res = cli.Get("/services/check_identifier.php", params, httplib::Headers{});
    if (!res || res->status != 200) return false;
    json j = json::parse(res->body, nullptr, false);
    if (j.is_discarded()) return false;
    return j.value("code", "") == "available";
}

std::vector<File> Item::filter_files(const json& item_files,
                                      const std::vector<std::string>& files,
                                      const std::vector<std::string>& formats,
                                      const std::string& glob_pattern,
                                      const std::string& exclude_pattern,
                                      bool on_the_fly) const {
    std::vector<File> result;

    json all_files = item_files;

    if (on_the_fly) {
        std::vector<std::pair<std::string, std::string>> otf_entries = {
            {"EPUB", identifier + ".epub"},
            {"MOBI", identifier + ".mobi"},
            {"DAISY", identifier + "_daisy.zip"},
            {"MARCXML", identifier + "_archive_marc.xml"},
        };
        for (auto& [fmt, fname] : otf_entries) {
            json entry;
            entry["name"] = fname;
            entry["format"] = fmt;
            entry["otf"] = true;
            all_files.push_back(entry);
        }
    }

    if (files.empty() && formats.empty() && glob_pattern.empty()) {
        for (auto& f : all_files) {
            std::string fname = f.value("name", "");
            if (!fname.empty()) {
                result.push_back(get_file(fname, f));
            }
        }
        return result;
    }

    for (auto& f : all_files) {
        std::string fname = f.value("name", "");
        std::string fmt = f.value("format", "");

        if (fname.empty()) continue;

        if (!files.empty()) {
            if (std::find(files.begin(), files.end(), fname) != files.end()) {
                result.push_back(get_file(fname, f));
                continue;
            }
        }

        if (!formats.empty()) {
            if (std::find(formats.begin(), formats.end(), fmt) != formats.end()) {
                result.push_back(get_file(fname, f));
                continue;
            }
        }

        if (!glob_pattern.empty()) {
            auto patterns = flatten_pipe_patterns(glob_pattern);
            auto exclude_patterns = flatten_pipe_patterns(exclude_pattern);
            bool matched = false;
            for (auto& p : patterns) {
                if (fnmatch(p, fname)) {
                    matched = true;
                    break;
                }
            }
            if (matched) {
                bool excluded = false;
                for (auto& e : exclude_patterns) {
                    if (fnmatch(e, fname)) {
                        excluded = true;
                        break;
                    }
                }
                if (!excluded) {
                    result.push_back(get_file(fname, f));
                }
            }
        }
    }

    return result;
}

File Item::get_file(const std::string& file_name,
                    const json& file_metadata) const {
    return File(*const_cast<Item*>(this), file_name, file_metadata);
}

std::vector<File> Item::get_files(const std::vector<std::string>& files,
                                   const std::vector<std::string>& formats,
                                   const std::string& glob_pattern,
                                   const std::string& exclude_pattern,
                                   bool on_the_fly) const {
    return filter_files(files_list, files, formats, glob_pattern, exclude_pattern, on_the_fly);
}

std::vector<int> Item::download(
    const std::vector<std::string>& files,
    const std::vector<std::string>& formats,
    const std::string& glob_pattern,
    const std::string& exclude_pattern,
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
    bool count_views,
    ProgressCallback progress_cb) const {

    auto targets = get_files(files, formats, glob_pattern, exclude_pattern, on_the_fly);

    if (is_dark || metadata.empty()) {
        return {};
    }

    std::vector<int> results;
    int errors = 0;

    for (auto& f : targets) {
        std::string local_path;
        if (no_directory) {
            local_path = f.name;
        } else {
            local_path = identifier + "/" + f.name;
        }

        if (dry_run) {
            std::cout << f.url << std::endl;
            continue;
        }

        try {
            auto res = f.download(local_path, verbose, ignore_existing,
                                  checksum, checksum_archive, destdir,
                                  retries, ignore_errors, true,
                                  false, json::object(),
                                  count_views, "", "", progress_cb);
            if (res) {
                results.push_back(res->status);
            } else {
                results.push_back(-1);
            }
        } catch (const std::exception&) {
            if (!ignore_errors) throw;
            results.push_back(-1);
            errors++;
        }
    }

    return results;
}

std::vector<int> Item::upload(
    const std::vector<std::string>& file_paths,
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
    bool debug,
    bool validate_identifier,
    ProgressCallback progress_cb) const {

    std::vector<int> results;
    for (auto& fp : file_paths) {
        auto status = upload_file(fp, "", metadata, json::object(), headers,
                                   access_key, secret_key, queue_derive, verbose,
                                   verify, checksum, delete_after, retries,
                                   debug, validate_identifier, progress_cb);
        results.push_back(status);
    }
    return results;
}

int Item::upload_file(
    const std::string& file_path,
    const std::string& key,
    const json& metadata,
    const json& file_metadata,
    const httplib::Headers& headers,
    const std::string& access_key,
    const std::string& secret_key,
    bool queue_derive,
    bool verbose,
    bool verify,
    bool checksum,
    bool delete_after,
    int retries,
    bool debug,
    bool validate_identifier,
    ProgressCallback progress_cb) const {

    if (!session) return -1;

    std::string ak = access_key.empty() ? session->access_key : access_key;
    std::string sk = secret_key.empty() ? session->secret_key : secret_key;

    if (validate_identifier) {
        validate_s3_identifier(identifier);
    }

    std::string remote_key = key;
    if (remote_key.empty()) {
        remote_key = fs::path(file_path).filename().string();
    }

    std::string s3_url = session->protocol + "//s3.us.archive.org";
    std::string path = "/" + identifier + "/" + url_encode(remote_key);

    int64_t size = get_file_size(file_path);
    (void)size;

    std::string md5_sum;
    bool do_checksum = checksum || verify || delete_after;
    if (do_checksum) {
        std::ifstream in(file_path, std::ios::binary);
        if (in.is_open()) {
            md5_sum = get_md5(in);
        }
    }

    if (checksum) {
        auto existing_file = get_file(remote_key);
        if (existing_file.exists && existing_file.md5 == md5_sum) {
            std::cerr << " " << remote_key << " already exists, skipping." << std::endl;
            if (delete_after) {
                fs::remove(file_path);
            }
            return 200;
        }
    }

    S3Request req("PUT", s3_url + path, headers, "",
                  metadata, file_metadata, queue_derive, ak, sk);
    auto req_headers = req.prepare_headers();

    if (verify || delete_after) {
        if (md5_sum.empty()) {
            std::ifstream in(file_path, std::ios::binary);
            if (in.is_open()) md5_sum = get_md5(in);
        }
        if (!md5_sum.empty()) {
            req_headers.emplace("Content-MD5", md5_sum);
        }
    }

    std::ifstream in(file_path, std::ios::binary | std::ios::ate);
    if (!in.is_open()) {
        throw std::runtime_error("Cannot open file: " + file_path);
    }
    size_t fsize = in.tellg();
    in.seekg(0);
    std::string file_content((std::istreambuf_iterator<char>(in)),
                             std::istreambuf_iterator<char>());

    if (debug) {
        return 200;
    }

    httplib::Client cli(s3_url);
    cli.set_connection_timeout(120);
    cli.set_read_timeout(300);

    req_headers.emplace("x-archive-size-hint", std::to_string(fsize));
    if (fsize == 0) {
        req_headers.emplace("Content-Length", "0");
    }

    auto res = cli.Put(path.c_str(), req_headers, file_content,
                        "application/octet-stream");

    if (verbose) {
        std::cerr << " uploading " << remote_key;
        if (res) {
            std::cerr << " - " << (res->status == 200 ? "success" : "failed");
        } else {
            std::cerr << " - failed";
        }
        std::cerr << std::endl;
    }

    if (delete_after && res && res->status == 200) {
        fs::remove(file_path);
    }

    return res ? res->status : -1;
}

httplib::Result Item::modify_metadata(
    const json& md,
    const std::string& target,
    bool append,
    const json& expect,
    bool append_list,
    bool insert,
    int priority,
    const std::string& access_key,
    const std::string& secret_key,
    bool debug,
    bool reduced_priority,
    bool refresh_after) const {

    if (!session) return httplib::Result{};

    std::string ak = access_key.empty() ? session->access_key : access_key;
    std::string sk = secret_key.empty() ? session->secret_key : secret_key;

    httplib::Headers h;
    MetadataRequest req("POST", "/metadata/" + identifier, md, h, item_metadata, target,
                        priority, ak, sk, append, expect,
                        append_list, insert, reduced_priority);

    auto [body, headers] = req.prepare();

    if (debug) {
        httplib::Response resp;
        resp.status = 200;
        resp.body = body;
        return httplib::Result(std::make_unique<httplib::Response>(std::move(resp)),
                                httplib::Error::Success);
    }

    httplib::Client cli(session->protocol + "//" + session->host);
    cli.set_connection_timeout(60);

    auto res = cli.Post(("/metadata/" + identifier).c_str(), headers, body,
                         "application/x-www-form-urlencoded");

    if (refresh_after) {
        const_cast<Item*>(this)->refresh();
    }

    return res;
}

httplib::Result Item::get_review() const {
    if (!session) return httplib::Result{};
    auto auth = S3Auth(session->access_key, session->secret_key);
    httplib::Client cli(session->protocol + "//" + session->host);
    httplib::Params params = {{"identifier", identifier}};
    auto h = auth.apply({});
    auto res = cli.Get("/services/reviews.php", params, h);
    return res;
}

httplib::Result Item::review(const std::string& title, const std::string& body,
                              int stars) const {
    if (!session) return httplib::Result{};
    auto auth = S3Auth(session->access_key, session->secret_key);
    httplib::Client cli(session->protocol + "//" + session->host);
    httplib::Params params = {{"identifier", identifier}};

    json j;
    j["title"] = title;
    j["body"] = body;
    if (stars > 0) j["stars"] = stars;

    auto h = auth.apply({});
    h.emplace("Content-Type", "application/json");

    auto path = httplib::append_query_params("/services/reviews.php", params);
    auto res = cli.Post(path, h, j.dump(), "application/json");
    return res;
}

httplib::Result Item::index_review(const std::string& username,
                                    const std::string& screenname,
                                    const std::string& itemname) const {
    if (!session) return httplib::Result{};
    auto auth = S3Auth(session->access_key, session->secret_key);
    httplib::Client cli(session->protocol + "//" + session->host);
    httplib::Params params = {{"identifier", identifier}};

    json data;
    data["noindex"] = "0";
    if (!username.empty()) data["username"] = username;
    else if (!screenname.empty()) data["screenname"] = screenname;
    else if (!itemname.empty()) data["itemname"] = itemname;

    auto h = auth.apply({});
    auto path = httplib::append_query_params("/services/reviews.php", params);
    auto res = cli.Put(path, h, data.dump(), "application/json");
    return res;
}

httplib::Result Item::noindex_review(const std::string& username,
                                      const std::string& screenname,
                                      const std::string& itemname) const {
    if (!session) return httplib::Result{};
    auto auth = S3Auth(session->access_key, session->secret_key);
    httplib::Client cli(session->protocol + "//" + session->host);
    httplib::Params params = {{"identifier", identifier}};

    json data;
    data["noindex"] = "1";
    if (!username.empty()) data["username"] = username;
    else if (!screenname.empty()) data["screenname"] = screenname;
    else if (!itemname.empty()) data["itemname"] = itemname;

    auto h = auth.apply({});
    auto path = httplib::append_query_params("/services/reviews.php", params);
    auto res = cli.Put(path, h, data.dump(), "application/json");
    return res;
}

httplib::Result Item::delete_review(const std::string& username,
                                     const std::string& screenname,
                                     const std::string& itemname) const {
    if (!session) return httplib::Result{};
    auto auth = S3Auth(session->access_key, session->secret_key);
    httplib::Client cli(session->protocol + "//" + session->host);
    httplib::Params params = {{"identifier", identifier}};

    json data;
    if (!username.empty()) data["username"] = username;
    else if (!screenname.empty()) data["screenname"] = screenname;
    else if (!itemname.empty()) data["itemname"] = itemname;

    auto h = auth.apply({});
    auto path = httplib::append_query_params("/services/reviews.php", params);
    auto res = cli.Delete(path, h, data.dump(), "application/json");
    return res;
}

// Tasks
json Item::get_task_summary(const json& params, const json& request_kwargs) const {
    if (!session) return json::object();
    return session->get_tasks_summary(identifier, params, request_kwargs);
}

bool Item::no_tasks_pending(const json& params, const json& request_kwargs) const {
    auto summary = get_task_summary(params, request_kwargs);
    for (auto& [k, v] : summary.items()) {
        if (v.get<int>() != 0) return false;
    }
    return true;
}

std::vector<CatalogTask> Item::get_all_item_tasks(const json& params,
                                                    const json& request_kwargs) const {
    json p = params;
    p["catalog"] = 1;
    p["history"] = 1;
    if (!session) return {};
    return session->get_tasks_list(identifier, p, request_kwargs);
}

std::vector<CatalogTask> Item::get_history(const json& params,
                                            const json& request_kwargs) const {
    json p = params;
    p["catalog"] = 0;
    p["history"] = 1;
    p["summary"] = 0;
    if (!session) return {};
    Catalog catalog(*const_cast<ArchiveSession*>(session), request_kwargs);
    return catalog.iter_tasks(p);
}

std::vector<CatalogTask> Item::get_catalog(const json& params,
                                             const json& request_kwargs) const {
    json p = params;
    p["catalog"] = 1;
    p["history"] = 0;
    p["summary"] = 0;
    if (!session) return {};
    Catalog catalog(*const_cast<ArchiveSession*>(session), request_kwargs);
    return catalog.iter_tasks(p);
}

// Derive/Fixer/Dark/Undark
httplib::Result Item::derive(int priority,
                              const std::string& remove_derived,
                              bool reduced_priority,
                              const json& data,
                              const httplib::Headers& headers) const {
    json d = data;
    if (!remove_derived.empty()) {
        d["args"]["remove_derived"] = remove_derived;
    }
    return session->submit_task(identifier, "derive.php", "", priority,
                                 d, headers, reduced_priority);
}

httplib::Result Item::fixer(const std::vector<std::string>& ops,
                             int priority,
                             bool reduced_priority,
                             const json& data,
                             const httplib::Headers& headers) const {
    json d = data;
    d["args"] = d.value("args", json::object());
    for (auto& op : ops) {
        d["args"][op] = "1";
    }
    return session->submit_task(identifier, "fixer.php", "", priority,
                                 d, headers, reduced_priority);
}

httplib::Result Item::undark(const std::string& comment,
                              int priority,
                              bool reduced_priority,
                              const json& data) const {
    return session->submit_task(identifier, "make_undark.php", comment,
                                 priority, data, {}, reduced_priority);
}

httplib::Result Item::dark(const std::string& comment,
                            int priority,
                            const json& data,
                            bool reduced_priority) const {
    return session->submit_task(identifier, "make_dark.php", comment,
                                 priority, data, {}, reduced_priority);
}

// Flags
httplib::Result Item::get_flags() const {
    if (!session) return httplib::Result{};
    httplib::Client cli(session->protocol + "//" + session->host);
    httplib::Params params = {{"identifier", identifier}};
    httplib::Headers h = {{"Accept", "text/json"}};
    return cli.Get("/services/flags/admin.php", params, h);
}

httplib::Result Item::add_flag(const std::string& category,
                                const std::string& user) const {
    if (!session) return httplib::Result{};
    httplib::Client cli(session->protocol + "//" + session->host);
    std::string user_val = user;
    if (user_val.empty()) {
        user_val = "@" + session->config.value("general", json::object())
                                .value("screenname", "");
    }
    httplib::Params params = {{"identifier", identifier},
                               {"category", category},
                               {"user", user_val}};
    httplib::Headers h = {{"Accept", "text/json"}};
    auto path = httplib::append_query_params("/services/flags/admin.php", params);
    return cli.Put(path, h, "", "");
}

httplib::Result Item::delete_flag(const std::string& category,
                                   const std::string& user) const {
    if (!session) return httplib::Result{};
    httplib::Client cli(session->protocol + "//" + session->host);
    std::string user_val = user;
    if (user_val.empty()) {
        user_val = "@" + session->config.value("general", json::object())
                                .value("screenname", "");
    }
    httplib::Params params = {{"identifier", identifier},
                               {"category", category},
                               {"user", user_val}};
    httplib::Headers h = {{"Accept", "text/json"}};
    auto path = httplib::append_query_params("/services/flags/admin.php", params);
    return cli.Delete(path, h);
}

httplib::Result Item::remove_from_simplelist(const std::string& parent,
                                               const std::string& list_name) const {
    if (!session) return httplib::Result{};
    json patch;
    patch["op"] = "delete";
    patch["parent"] = parent;
    patch["list"] = list_name;

    json data;
    data["-patch"] = patch.dump();
    data["-target"] = "simplelists";

    httplib::Client cli(session->protocol + "//" + session->host);
    std::string path = "/metadata/" + identifier;
    cli.set_connection_timeout(60);
    httplib::Headers h;
    return cli.Post(path, h, data.dump(), "application/json");
}

} // namespace internetarchive
