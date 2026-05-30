#pragma once
#include <string>
#include <vector>
#include <functional>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <regex>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace internetarchive {

// MD5 calculation
std::string get_md5(std::istream& stream);
std::string get_md5(const std::string& filepath);

// File utilities
int64_t get_file_size(const std::string& filepath);
int64_t get_file_size(std::istream& stream);
bool is_dir(const std::string& path);

// Path normalization
std::string norm_filepath(const std::string& fp);

// Glob pattern matching
std::vector<std::string> flatten_pipe_patterns(const std::string& pattern);
std::vector<std::string> flatten_pipe_patterns(const std::vector<std::string>& patterns);
bool fnmatch(const std::string& pattern, const std::string& name);

// S3 identifier validation
bool validate_s3_identifier(const std::string& identifier);

// URL encoding
std::string url_encode(const std::string& value);

// XML utilities
std::string get_s3_xml_text(const std::string& xml_str);

// JSON utilities
json deep_update(json& d, const json& u);
json remove_none(const json& obj);
json delete_items_from_dict(const json& d, const std::string& to_delete);
bool needs_quote(const std::string& s);

// Metadata key validation
bool is_valid_metadata_key(const std::string& name);

// Identifier list
class IdentifierListAsItems {
public:
    IdentifierListAsItems(const std::vector<std::string>& ids,
                          std::function<json(const std::string&)> fetcher);

    json operator[](size_t idx) const;
    json operator[](const std::string& identifier) const;
    size_t size() const;

private:
    std::vector<std::string> ids_;
    mutable std::vector<json> items_;
    std::function<json(const std::string&)> fetcher_;
};

// Cookie parsing
std::map<std::string, std::string> parse_dict_cookies(const std::string& value);

// Progress callback type
using ProgressCallback = std::function<void(int64_t downloaded, int64_t total)>;

// Iterate directory recursively
std::vector<std::pair<std::string, std::string>> iter_directory(const std::string& directory);

// File size / count helpers
std::pair<int, int64_t> recursive_file_count_and_size(
    const std::vector<std::string>& files,
    const std::function<std::string(const std::string&)>& md5_fetcher = {});

// Exception re-raising helper
void reraise_modify(const std::exception& caught, const std::string& append_msg,
                    bool prepend = false);

// Windows path sanitization
std::string sanitize_filename(const std::string& name, bool avoid_colon = false);
bool is_windows();

} // namespace internetarchive
