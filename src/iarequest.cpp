#include "internetarchive/iarequest.h"
#include "internetarchive/auth.h"
#include "internetarchive/exceptions.h"
#include "internetarchive/utils.h"

#include <regex>
#include <algorithm>
#include <cctype>

namespace internetarchive {

// ---- prepare_metadata ----

static std::string get_base_key(const std::string& key) {
    auto pos = key.find('[');
    return key.substr(0, pos);
}

static bool is_indexed_key(const std::string& key) {
    return key.find('[') != std::string::npos && key.find(']') != std::string::npos;
}

static std::string remove_none_from_value(const std::string& val) {
    if (val == "REMOVE_TAG") return "";
    return val;
}

json prepare_metadata(const json& metadata,
                       const json& source_metadata,
                       bool append,
                       bool append_list,
                       bool insert) {
    json prepared;
    json source = source_metadata.is_null() ? json::object() : source_metadata;
    json indexed_keys;

    // Process non-indexed keys
    for (auto& [key, value] : metadata.items()) {
        if (is_indexed_key(key)) continue;

        if (append_list && source.contains(key)) {
            json existing = source[key];
            if (!existing.is_array()) {
                existing = json::array({existing});
            }
            bool found = false;
            for (auto& e : existing) {
                if (e == value) { found = true; break; }
            }
            if (!found) {
                existing.push_back(value);
            }
            prepared[key] = existing;
        } else if (append && source.contains(key)) {
            if (source[key].is_array()) {
                throw std::invalid_argument(
                    "Cannot append to list metadata with 'append' flag; "
                    "use 'append_list' instead.");
            }
            prepared[key] = source[key].get<std::string>() + " " + value.get<std::string>();
        } else {
            prepared[key] = value;
        }
    }

    // Process indexed keys like subject[0], subject[1], etc
    for (auto& [key, value] : metadata.items()) {
        if (!is_indexed_key(key)) continue;

        std::string base = get_base_key(key);
        int idx = -1;
        std::smatch m;
        std::string skey = key;
        if (std::regex_search(skey, m, std::regex(R"(\[(\d+)\])"))) {
            idx = std::stoi(m[1].str());
        }
        if (idx < 0) continue;

        if (!indexed_keys.contains(base)) {
            if (source.contains(base) && source[base].is_array()) {
                indexed_keys[base] = source[base];
            } else if (source.contains(base)) {
                indexed_keys[base] = json::array({source[base]});
            } else {
                indexed_keys[base] = json::array();
            }
        }

        auto& arr = indexed_keys[base];
        while (arr.size() <= (size_t)idx) {
            arr.push_back(nullptr);
        }

        if (value.is_string() && value.get<std::string>() == "REMOVE_TAG") {
            arr[idx] = nullptr;
        } else if (insert) {
            // Remove existing
            auto it = std::find(arr.begin(), arr.end(), value);
            if (it != arr.end()) arr.erase(it);
            // Insert at idx
            if (idx < (int)arr.size()) {
                arr.insert(arr.begin() + idx, value);
            } else {
                arr.push_back(value);
            }
        } else {
            arr[idx] = value;
        }
    }

    // Merge indexed keys into prepared
    for (auto& [key, val] : indexed_keys.items()) {
        json cleaned = json::array();
        for (auto& v : val) {
            if (!v.is_null()) {
                cleaned.push_back(v);
            }
        }
        prepared[key] = cleaned;
    }

    return prepared;
}

// ---- prepare_patch ----

static json create_patch_tests(const json& expect) {
    json tests = json::array();
    for (auto& [key, value] : expect.items()) {
        std::string path = "/" + key;
        // Handle indexed path like "subject[0]"
        std::smatch m;
        if (std::regex_search(key, m, std::regex(R"(^(.+?)\[(\d+)\]$)"))) {
            path = "/" + m[1].str() + "/" + m[2].str();
        }
        json op;
        op["op"] = "test";
        op["path"] = path;
        op["value"] = value;
        tests.push_back(op);
    }
    return tests;
}

json prepare_patch(const json& metadata,
                   const json& source_metadata,
                   bool append,
                   const json& expect,
                   bool append_list,
                   bool insert) {
    json source = source_metadata;
    json destination;

    if (metadata.is_array()) {
        destination = metadata;
    } else {
        destination = prepare_metadata(metadata, source, append, append_list, insert);
    }

    // Deep merge destination over source
    if (source.is_object() && destination.is_object()) {
        for (auto& [key, val] : destination.items()) {
            source[key] = val;
        }
        // Handle REMOVE_TAG
        source = delete_items_from_dict(source, "REMOVE_TAG");
    } else if (metadata.is_array()) {
        source = destination;
    } else if (destination.is_array()) {
        source = destination;
    } else {
        source = json::array({destination});
    }

    // Generate JSON Patch using nlohmann's diff
    json patch = json::diff(source_metadata, source);
    json tests = create_patch_tests(expect);

    // Prepend tests to patch
    json result = json::array();
    for (auto& t : tests) result.push_back(t);
    for (auto& p : patch) result.push_back(p);

    return result;
}

json prepare_target_patch(const json& metadata,
                          const json& source_metadata,
                          bool append,
                          const std::string& target,
                          bool append_list,
                          bool insert,
                          const json& expect) {
    // Navigate to target in source_metadata
    std::vector<std::string> parts;
    std::stringstream ss(target);
    std::string part;
    while (std::getline(ss, part, '/')) {
        if (!part.empty()) parts.push_back(part);
    }

    json current_source = source_metadata;
    for (auto& p : parts) {
        if (current_source.contains(p)) {
            current_source = current_source[p];
        } else if (current_source.is_array()) {
            int idx = std::stoi(p);
            if (idx >= 0 && idx < (int)current_source.size()) {
                current_source = current_source[idx];
            } else {
                return json::array();
            }
        } else {
            return json::array();
        }
    }

    return prepare_patch(metadata, current_source, append, expect, append_list, insert);
}

json prepare_files_patch(const json& metadata,
                         const json& files_metadata,
                         const std::string& target,
                         bool append,
                         bool append_list,
                         bool insert,
                         const json& expect) {
    if (!files_metadata.is_array()) return json::array();

    // target is like "files/foo.txt"
    auto pos = target.find('/');
    std::string filename = (pos != std::string::npos) ? target.substr(pos + 1) : target;

    for (auto& file_meta : files_metadata) {
        if (file_meta.contains("name") && file_meta["name"] == filename) {
            return prepare_patch(metadata, file_meta, append, expect, append_list, insert);
        }
    }

    return json::array();
}

// ---- S3Request ----

S3Request::S3Request(const std::string& method,
                     const std::string& url,
                     const httplib::Headers& headers,
                     const std::string& data,
                     const json& metadata,
                     const json& file_metadata,
                     bool queue_derive,
                     const std::string& access_key,
                     const std::string& secret_key)
    : method(method), url(url), headers(headers), data(data),
      metadata(metadata), file_metadata(file_metadata),
      queue_derive(queue_derive),
      access_key(access_key), secret_key(secret_key) {}

httplib::Headers S3Request::prepare_headers() const {
    httplib::Headers h = headers;

    auto add_meta_headers = [&](const json& meta, const std::string& prefix) {
        if (meta.is_null()) return;
        for (auto& [key, value] : meta.items()) {
            if (value.is_null()) continue;
            std::string header_key = "x-archive-" + prefix + key;
            std::replace(header_key.begin(), header_key.end(), '_', '-');

            if (value.is_array()) {
                for (size_t i = 0; i < value.size(); ++i) {
                    std::string idx_key = "x-archive-" + prefix
                        + (i < 10 ? "0" : "") + std::to_string(i) + "-" + key;
                    std::replace(idx_key.begin(), idx_key.end(), '_', '-');
                    std::string val = value[i].get<std::string>();
                    if (needs_quote(val)) {
                        val = "uri(" + url_encode(val) + ")";
                    }
                    h.emplace(idx_key, val);
                }
            } else {
                std::string val = value.get<std::string>();
                if (needs_quote(val)) {
                    val = "uri(" + url_encode(val) + ")";
                }
                h.emplace(header_key, val);
            }
        }
    };

    h.emplace("x-archive-auto-make-bucket", "1");
    h.emplace("x-archive-queue-derive", queue_derive ? "1" : "0");

    add_meta_headers(metadata, "meta");
    add_meta_headers(file_metadata, "filemeta");

    // Apply S3 auth
    if (!access_key.empty() && !secret_key.empty()) {
        S3Auth auth(access_key, secret_key);
        h = auth.apply(h);
    }

    return h;
}

// ---- MetadataRequest ----

MetadataRequest::MetadataRequest(const std::string& method,
                                 const std::string& url,
                                 const json& metadata,
                                 const httplib::Headers& headers,
                                 const json& source_metadata,
                                 const std::string& target,
                                 int priority,
                                 const std::string& access_key,
                                 const std::string& secret_key,
                                 bool append,
                                 const json& expect,
                                 bool append_list,
                                 bool insert,
                                 bool reduced_priority)
    : method(method), url(url), metadata(metadata), headers(headers),
      source_metadata(source_metadata), target(target), priority(priority),
      access_key(access_key), secret_key(secret_key),
      append(append), expect(expect), append_list(append_list),
      insert(insert), reduced_priority(reduced_priority) {}

static bool is_multi_target(const json& metadata) {
    if (metadata.is_array()) return true;
    for (auto& [key, val] : metadata.items()) {
        if (key.find('/') != std::string::npos) return true;
        if (val.is_object()) return true;
    }
    return false;
}

static std::string encode_form_data(const json& data) {
    std::string body;
    for (auto& [key, value] : data.items()) {
        if (!body.empty()) body += "&";
        const std::string value_string = value.is_string()
            ? value.get<std::string>()
            : value.dump();
        body += url_encode(key) + "=" + url_encode(value_string);
    }
    return body;
}

std::pair<std::string, httplib::Headers> MetadataRequest::prepare() const {
    httplib::Headers h = headers;
    if (reduced_priority) {
        h.emplace("X-Accept-Reduced-Priority", "1");
    }

    json source = source_metadata;
    std::string body_data;

    if (source.is_null() || source.empty()) {
        // Fetch source metadata
        httplib::Client cli(url);
        auto res = cli.Get("/");
        if (res && res->status == 200) {
            source = json::parse(res->body, nullptr, false);
        }
        if (source.is_discarded()) {
            source = json::object();
        }
    }

    if (is_multi_target(metadata)) {
        json changes = json::array();
        if (!target.empty()) {
            json single;
            single["target"] = target;
            single["patch"] = metadata;
            changes.push_back(single);
        } else {
            for (auto& [key, val] : metadata.items()) {
                json entry;
                entry["target"] = key;
                entry["patch"] = val;
                changes.push_back(entry);
            }
        }

        json data_obj;
        data_obj["-changes"] = changes.dump();
        data_obj["priority"] = (priority == 0) ? -5 : priority;
        body_data = encode_form_data(data_obj);
    } else {
        std::string tgt = target.empty() ? "metadata" : target;
        json patch;

        if (tgt == "metadata") {
            if (source.contains("metadata")) {
                patch = prepare_patch(metadata, source["metadata"], append, expect, append_list, insert);
            } else {
                throw ItemLocateError("Item cannot be located because it is dark or does not exist.");
            }
        } else if (tgt.find("files/") == 0) {
            if (source.contains("files")) {
                patch = prepare_files_patch(metadata, source["files"], tgt, append, append_list, insert, expect);
            }
        } else {
            patch = prepare_target_patch(metadata, source, append, tgt, append_list, insert, expect);
        }

        json data_obj;
        data_obj["-patch"] = patch.dump();
        data_obj["-target"] = tgt;
        data_obj["priority"] = (priority == 0) ? -5 : priority;
        body_data = encode_form_data(data_obj);
    }

    h.emplace("Content-Type", "application/x-www-form-urlencoded");
    if (!access_key.empty() && !secret_key.empty()) {
        S3PostAuth auth(access_key, secret_key);
        body_data = auth.append_to_body(body_data);
    }

    return {body_data, h};
}

} // namespace internetarchive
