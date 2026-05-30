#pragma once
#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace internetarchive {

json get_auth_config(const std::string& email, const std::string& password,
                     const std::string& host = "archive.org");

std::string write_config_file(const json& auth_config,
                              const std::string& config_file = "");

json parse_config_file(const std::string& config_file = "");

json get_config(const json& config = {},
                const std::string& config_file = "");

} // namespace internetarchive
