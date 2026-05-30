#pragma once
#include <string>
#include <vector>

namespace ia {

struct CliOptions {
    bool verbose = false;
    bool debug = false;
    bool help = false;
    std::string config_file;
};

int print_usage(const std::string& program_name, const std::string& error = "");
std::vector<std::string> parse_comma_list(const std::string& s);

} // namespace ia
