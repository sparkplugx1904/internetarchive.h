#pragma once
#include <string>
#include <vector>
#include <memory>
#include <nlohmann/json.hpp>
#include <httplib.h>

using json = nlohmann::json;

namespace internetarchive {

class ArchiveSession;
class Item;

class SearchIterator {
public:
    using iterator_category = std::input_iterator_tag;
    using value_type = json;
    using difference_type = std::ptrdiff_t;
    using pointer = const json*;
    using reference = const json&;

    SearchIterator() = default;
    explicit SearchIterator(std::vector<json> results);
    reference operator*() const;
    pointer operator->() const;
    SearchIterator& operator++();
    bool operator!=(const SearchIterator& other) const;
    const json& get() const { return current_; }

    int num_found() const { return num_found_; }
    void set_num_found(int n) { num_found_ = n; }

private:
    std::vector<json> results_;
    json current_;
    size_t index_ = 0;
    int num_found_ = 0;
};

class Search {
public:
    Search(ArchiveSession& session, const std::string& query,
           const std::vector<std::string>& fields = {},
           const std::vector<std::string>& sorts = {},
           const json& params = {},
           bool full_text_search = false,
           bool dsl_fts = false,
           const json& request_kwargs = {},
           int max_retries = 5);

    SearchIterator iter_as_results();
    SearchIterator iter_as_items();

    SearchIterator begin();
    SearchIterator end() { return SearchIterator{}; }

    int num_found();

    ArchiveSession* session = nullptr;
    std::string query;
    std::vector<std::string> fields;
    std::vector<std::string> sorts;
    json params;
    bool full_text_search;
    bool dsl_fts;
    json request_kwargs;
    int max_retries;

private:
    int num_found_ = 0;
    bool num_found_fetched_ = false;

    std::vector<json> fetch_results();
    std::vector<json> fetch_advanced_search();
    std::vector<json> fetch_scrape();
    std::vector<json> fetch_fts();
};

} // namespace internetarchive
