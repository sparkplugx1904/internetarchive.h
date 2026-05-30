#include "internetarchive/search.h"
#include "internetarchive/session.h"
#include "internetarchive/auth.h"
#include "internetarchive/utils.h"
#include "internetarchive/item.h"

#include <sstream>
#include <algorithm>
#include <regex>

namespace internetarchive {

// ---- SearchIterator ----

SearchIterator::SearchIterator(std::vector<json> results)
    : results_(std::move(results)), index_(0) {
    if (!results_.empty()) {
        current_ = results_[0];
    }
}

const json& SearchIterator::operator*() const {
    return current_;
}

const json* SearchIterator::operator->() const {
    return &current_;
}

SearchIterator& SearchIterator::operator++() {
    ++index_;
    if (index_ < results_.size()) {
        current_ = results_[index_];
    } else {
        results_.clear();
        current_ = json();
    }
    return *this;
}

bool SearchIterator::operator!=(const SearchIterator& other) const {
    return index_ != other.index_ || results_.size() != other.results_.size();
}

// ---- Search ----

Search::Search(ArchiveSession& session, const std::string& query,
               const std::vector<std::string>& fields,
               const std::vector<std::string>& sorts,
               const json& params,
               bool full_text_search,
               bool dsl_fts,
               const json& request_kwargs,
               int max_retries)
    : session(&session), query(query), fields(fields), sorts(sorts),
      params(params), full_text_search(full_text_search || dsl_fts),
      dsl_fts(dsl_fts), request_kwargs(request_kwargs),
      max_retries(max_retries) {

    if (this->full_text_search && !this->dsl_fts) {
        this->query = "!L " + this->query;
    }
}

SearchIterator Search::iter_as_results() {
    auto results = fetch_results();
    SearchIterator it(results);
    it.set_num_found(num_found());
    return it;
}

SearchIterator Search::begin() {
    return iter_as_results();
}

SearchIterator Search::iter_as_items() {
    auto results = fetch_results();
    // Convert to item references
    std::vector<json> items;
    for (auto& r : results) {
        if (r.contains("identifier")) {
            auto item = session->get_item(r["identifier"].get<std::string>());
            json item_json = item.item_metadata;
            items.push_back(item_json);
        }
    }
    SearchIterator it(items);
    it.set_num_found(num_found());
    return it;
}

int Search::num_found() {
    if (num_found_fetched_) return num_found_;

    if (!full_text_search) {
        if (params.contains("page")) {
            // Advanced search
            json temp_params;
            if (!fields.empty()) {
                for (auto& f : fields) temp_params["fl"] = f;
            }
            temp_params["q"] = query;
            temp_params["output"] = "json";

            httplib::Client cli(session->protocol + "//" + session->host);
            httplib::Params hp;
            hp.emplace("q", query);
            hp.emplace("output", "json");
            httplib::Headers auth_h;
            if (!session->access_key.empty() && !session->secret_key.empty()) {
                S3Auth auth(session->access_key, session->secret_key);
                auth_h = auth.apply(auth_h);
            }

            auto res = cli.Get("/advancedsearch.php", hp, auth_h);
            if (res && res->status == 200) {
                json j = json::parse(res->body, nullptr, false);
                if (!j.is_discarded()) {
                    num_found_ = j.value("response", json::object())
                                  .value("numFound", 0);
                }
            }
        } else {
            // Scrape
            httplib::Client cli(session->protocol + "//" + session->host);
            httplib::Params hp;
            hp.emplace("q", query);
            hp.emplace("total_only", "true");
            httplib::Headers auth_h;
            if (!session->access_key.empty() && !session->secret_key.empty()) {
                S3Auth auth(session->access_key, session->secret_key);
                auth_h = auth.apply(auth_h);
            }

            auto scrape_path = httplib::append_query_params("/services/search/v1/scrape", hp);
            auto res = cli.Post(scrape_path, auth_h, "",
                                "application/x-www-form-urlencoded");
            if (res && res->status == 200) {
                json j = json::parse(res->body, nullptr, false);
                if (!j.is_discarded()) {
                    num_found_ = j.value("total", 0);
                }
            }
        }
    } else {
        // FTS
        httplib::Client cli("https://be-api.us.archive.org");
        httplib::Headers auth_h;
        if (!session->access_key.empty() && !session->secret_key.empty()) {
            S3Auth auth(session->access_key, session->secret_key);
            auth_h = auth.apply(auth_h);
        }
        json body;
        body["q"] = query;
        body["size"] = "0";

        auto res = cli.Post("/ia-pub-fts-api", auth_h, body.dump(), "application/json");
        if (res && res->status == 200) {
            json j = json::parse(res->body, nullptr, false);
            if (!j.is_discarded()) {
                num_found_ = j.value("hits", json::object())
                              .value("total", 0);
            }
        }
    }

    num_found_fetched_ = true;
    return num_found_;
}

std::vector<json> Search::fetch_results() {
    if (full_text_search) {
        return fetch_fts();
    }
    if (params.contains("user_aggs")) {
        // Not fully supported
        return {};
    }
    if (params.contains("page")) {
        return fetch_advanced_search();
    }
    return fetch_scrape();
}

std::vector<json> Search::fetch_advanced_search() {
    std::vector<json> results;

    if (!session) return results;

    httplib::Headers auth_h;
    if (!session->access_key.empty() && !session->secret_key.empty()) {
        S3Auth auth(session->access_key, session->secret_key);
        auth_h = auth.apply(auth_h);
    }

    httplib::Client cli(session->protocol + "//" + session->host);
    httplib::Params hp;
    hp.emplace("q", query);
    hp.emplace("output", "json");

    // Add fields
    std::vector<std::string> all_fields = fields;
    if (std::find(all_fields.begin(), all_fields.end(), "identifier") == all_fields.end()) {
        all_fields.push_back("identifier");
    }
    for (size_t i = 0; i < all_fields.size(); ++i) {
        hp.emplace("fl[" + std::to_string(i) + "]", all_fields[i]);
    }

    // Add sorts
    for (size_t i = 0; i < sorts.size(); ++i) {
        hp.emplace("sort[" + std::to_string(i) + "]", sorts[i]);
    }

    // Add other params
    for (auto& [k, v] : params.items()) {
        if (k != "q" && k != "output") {
            hp.emplace(k, v.is_string() ? v.get<std::string>() : v.dump());
        }
    }

    cli.set_read_timeout(std::chrono::seconds(300));
    auto res = cli.Get("/advancedsearch.php", hp, auth_h);

    if (!res || res->status != 200) return results;

    json j = json::parse(res->body, nullptr, false);
    if (j.is_discarded()) return results;

    if (j.contains("error")) {
        results.push_back(j);
        return results;
    }

    num_found_ = j.value("response", json::object()).value("numFound", 0);
    num_found_fetched_ = true;

    auto docs = j.value("response", json::object()).value("docs", json::array());
    for (auto& doc : docs) {
        results.push_back(doc);
    }

    return results;
}

std::vector<json> Search::fetch_scrape() {
    std::vector<json> results;

    if (!session) return results;

    httplib::Headers auth_h;
    if (!session->access_key.empty() && !session->secret_key.empty()) {
        S3Auth auth(session->access_key, session->secret_key);
        auth_h = auth.apply(auth_h);
    }

    httplib::Client cli(session->protocol + "//" + session->host);
    httplib::Params hp;
    hp.emplace("q", query);

    // Add fields
    if (!fields.empty()) {
        std::string fields_str;
        for (size_t i = 0; i < fields.size(); ++i) {
            if (i > 0) fields_str += ",";
            fields_str += fields[i];
        }
        hp.emplace("fields", fields_str);
    }

    // Add sorts
    if (!sorts.empty()) {
        std::string sorts_str;
        for (size_t i = 0; i < sorts.size(); ++i) {
            if (i > 0) sorts_str += ",";
            sorts_str += sorts[i];
        }
        hp.emplace("sorts", sorts_str);
    }

    cli.set_read_timeout(std::chrono::seconds(300));

    int total = 0;
    while (true) {
        auto scrape_path = httplib::append_query_params("/services/search/v1/scrape", hp);
        auto res = cli.Post(scrape_path, auth_h, "",
                            "application/x-www-form-urlencoded");

        if (!res || res->status != 200) break;

        json j = json::parse(res->body, nullptr, false);
        if (j.is_discarded()) break;

        if (j.contains("error")) {
            results.push_back(j);
            break;
        }

        if (total == 0) {
            total = j.value("total", 0);
            num_found_ = total;
            num_found_fetched_ = true;
        }

        auto items = j.value("items", json::array());
        for (auto& item : items) {
            results.push_back(item);
        }

        if (!j.contains("cursor")) {
            if ((int)results.size() != total) {
                // Timeout
            }
            break;
        }

        hp.emplace("cursor", j["cursor"].get<std::string>());
    }

    return results;
}

std::vector<json> Search::fetch_fts() {
    std::vector<json> results;

    if (!session) return results;

    httplib::Headers auth_h;
    if (!session->access_key.empty() && !session->secret_key.empty()) {
        S3Auth auth(session->access_key, session->secret_key);
        auth_h = auth.apply(auth_h);
    }

    httplib::Client cli("https://be-api.us.archive.org");

    json body;
    body["q"] = query;
    body["size"] = "10000";
    body["from"] = "0";
    body["scroll"] = "true";

    if (params.contains("scope")) {
        body["scope"] = params["scope"];
    }
    if (params.contains("size")) {
        body["scroll"] = false;
        body["size"] = params["size"];
    }

    while (true) {
        auto res = cli.Post("/ia-pub-fts-api", auth_h, body.dump(), "application/json");
        if (!res || res->status != 200) break;

        json j = json::parse(res->body, nullptr, false);
        if (j.is_discarded()) break;

        auto hits = j.value("hits", json::object()).value("hits", json::array());
        if (hits.empty()) break;

        for (auto& hit : hits) {
            results.push_back(hit);
        }

        if (body.value("scroll", true) == false) break;

        body["scroll_id"] = j.value("_scroll_id", "");
        if (body["scroll_id"].empty()) break;
    }

    return results;
}

} // namespace internetarchive
