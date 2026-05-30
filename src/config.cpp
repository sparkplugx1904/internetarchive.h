#include "internetarchive/config.h"
#include "internetarchive/auth.h"
#include "internetarchive/exceptions.h"
#include "internetarchive/utils.h"

#include <fstream>
#include <sstream>
#include <cstdlib>
#include <regex>

namespace internetarchive {

static std::string find_config_file(const std::string& config_file) {
    if (!config_file.empty()) {
        return config_file;
    }
    // Check IA_CONFIG_FILE env
    const char* env_file = std::getenv("IA_CONFIG_FILE");
    if (env_file && *env_file) {
        return env_file;
    }
    // Check XDG_CONFIG_HOME/internetarchive/ia.ini
    const char* xdg_home = std::getenv("XDG_CONFIG_HOME");
    std::string xdg_base;
    if (xdg_home && *xdg_home) {
        xdg_base = xdg_home;
    } else {
        const char* home = std::getenv("HOME");
        if (home && *home) {
            xdg_base = std::string(home) + "/.config";
        } else {
            const char* userprofile = std::getenv("USERPROFILE");
            if (userprofile && *userprofile) {
                xdg_base = std::string(userprofile) + "/.config";
            } else {
                return "";
            }
        }
    }

    std::string xdg_config = xdg_base + "/internetarchive/ia.ini";
    std::string legacy1 = xdg_base + "/ia.ini";
    std::string legacy2;

    const char* home = std::getenv("HOME");
    if (!home) home = std::getenv("USERPROFILE");
    if (home) legacy2 = std::string(home) + "/.ia";

    // Check files in order
    auto check = [](const std::string& p) -> bool {
        std::ifstream f(p);
        return f.good();
    };

    if (check(xdg_config)) return xdg_config;
    if (check(legacy1)) return legacy1;
    if (!legacy2.empty() && check(legacy2)) return legacy2;

    return xdg_config;
}

static json parse_ini(const std::string& filepath) {
    json result = json::object();

    std::ifstream file(filepath);
    if (!file.is_open()) return result;

    std::string line;
    std::string current_section;
    std::regex section_re(R"(\[([^\]]+)\])");
    std::regex kv_re(R"(^\s*([^=]+?)\s*=\s*(.*?)\s*$)");

    while (std::getline(file, line)) {
        // Trim
        line.erase(0, line.find_first_not_of(" \t\r\n"));
        line.erase(line.find_last_not_of(" \t\r\n") + 1);

        if (line.empty() || line[0] == '#' || line[0] == ';') continue;

        std::smatch match;
        if (std::regex_match(line, match, section_re)) {
            current_section = match[1].str();
            continue;
        }

        if (std::regex_match(line, match, kv_re)) {
            std::string key = match[1].str();
            std::string value = match[2].str();

            // Handle quoted values
            if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
                value = value.substr(1, value.size() - 2);
            }

            if (!current_section.empty()) {
                result[current_section][key] = value;
            }
        }
    }

    return result;
}

json get_auth_config(const std::string& email, const std::string& password,
                     const std::string& host) {
    std::string url = "https://" + host + "/services/xauthn/";
    httplib::Client cli(url);

    httplib::Params params = {{"op", "login"}};
    httplib::Params data = {{"email", email}, {"password", password}};

    auto res = cli.Post("/services/xauthn/?op=login",
                        httplib::Headers{},
                        "email=" + url_encode(email) + "&password=" + url_encode(password),
                        "application/x-www-form-urlencoded");

    if (!res || res->status != 200) {
        throw AuthenticationError("Authentication failed: could not connect to " + host);
    }

    json j = json::parse(res->body, nullptr, false);
    if (j.is_discarded() || !j.contains("success") || !j["success"].get<bool>()) {
        std::string msg = "Authentication failed";
        if (j.contains("error")) msg += ": " + j["error"].get<std::string>();
        throw AuthenticationError(msg);
    }

    json auth_config;
    auth_config["s3"]["access"] = j["values"]["s3"]["access"];
    auth_config["s3"]["secret"] = j["values"]["s3"]["secret"];
    auth_config["cookies"]["logged-in-user"] = j["values"]["cookies"]["logged-in-user"];
    auth_config["cookies"]["logged-in-sig"] = j["values"]["cookies"]["logged-in-sig"];
    auth_config["general"]["screenname"] = j["values"]["screenname"];

    return auth_config;
}

std::string write_config_file(const json& auth_config,
                               const std::string& config_file) {
    std::string path = config_file.empty() ? find_config_file("") : config_file;

    // Read existing config
    json existing = parse_ini(path);

    // Update with auth config
    if (auth_config.contains("s3")) {
        existing["s3"]["access"] = auth_config["s3"]["access"];
        existing["s3"]["secret"] = auth_config["s3"]["secret"];
    }
    if (auth_config.contains("cookies")) {
        existing["cookies"]["logged-in-user"] = auth_config["cookies"]["logged-in-user"];
        existing["cookies"]["logged-in-sig"] = auth_config["cookies"]["logged-in-sig"];
    }
    if (auth_config.contains("general")) {
        existing["general"]["screenname"] = auth_config["general"]["screenname"];
    }

    std::ofstream out(path);
    if (!out.is_open()) {
        // Try to create parent directories
        auto pos = path.find_last_of("/\\");
        if (pos != std::string::npos) {
            std::string dir = path.substr(0, pos);
            std::string mkdir_cmd;
#ifdef _WIN32
            mkdir_cmd = "if not exist \"" + dir + "\" mkdir \"" + dir + "\"";
#else
            mkdir_cmd = "mkdir -p \"" + dir + "\"";
#endif
            std::system(mkdir_cmd.c_str());
        }
        out.open(path);
    }

    if (!out.is_open()) {
        throw std::runtime_error("Cannot write config file: " + path);
    }

    // Write INI format
    for (auto& [section, values] : existing.items()) {
        out << "[" << section << "]\n";
        for (auto& [key, val] : values.items()) {
            out << key << " = " << val.get<std::string>() << "\n";
        }
        out << "\n";
    }

    return path;
}

json parse_config_file(const std::string& config_file) {
    std::string path = config_file.empty() ? find_config_file("") : config_file;
    json result = parse_ini(path);

    // Ensure sections exist
    if (!result.contains("s3")) {
        result["s3"]["access"] = nullptr;
        result["s3"]["secret"] = nullptr;
    }
    if (!result.contains("cookies")) {
        result["cookies"]["logged-in-user"] = nullptr;
        result["cookies"]["logged-in-sig"] = nullptr;
    }
    if (!result.contains("general")) {
        result["general"]["screenname"] = nullptr;
    }

    return result;
}

json get_config(const json& config, const std::string& config_file) {
    json result = parse_config_file(config_file);

    // Override from environment
    const char* env_access = std::getenv("IA_ACCESS_KEY_ID");
    const char* env_secret = std::getenv("IA_SECRET_ACCESS_KEY");

    if (env_access && env_secret) {
        result["s3"]["access"] = std::string(env_access);
        result["s3"]["secret"] = std::string(env_secret);
    } else if ((env_access && !env_secret) || (!env_access && env_secret)) {
        throw std::invalid_argument(
            "Both IA_ACCESS_KEY_ID and IA_SECRET_ACCESS_KEY environment "
            "variables must be set together, or neither should be set.");
    }

    // Override from passed config
    if (!config.is_null() && config.is_object()) {
        deep_update(result, config);
    }

    // Remove null values
    json cleaned = json::object();
    for (auto& [k, v] : result.items()) {
        if (!v.is_null()) {
            cleaned[k] = v;
        }
    }

    return cleaned;
}

} // namespace internetarchive
