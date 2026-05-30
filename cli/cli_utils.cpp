#include "cli_utils.h"
#include <iostream>
#include <sstream>

namespace ia {

int print_usage(const std::string& program_name, const std::string& error) {
    if (!error.empty()) {
        std::cerr << "Error: " << error << std::endl;
    }
    std::cout << "Usage: " << program_name << " <command> [options]" << std::endl;
    std::cout << std::endl;
    std::cout << "Commands:" << std::endl;
    std::cout << "  download     Download files from an item" << std::endl;
    std::cout << "  upload       Upload files to an item" << std::endl;
    std::cout << "  metadata     View or modify item metadata" << std::endl;
    std::cout << "  delete       Delete files from an item" << std::endl;
    std::cout << "  search       Search for items" << std::endl;
    std::cout << "  list         List items" << std::endl;
    std::cout << "  tasks        View item tasks" << std::endl;
    std::cout << "  reviews      Manage reviews" << std::endl;
    std::cout << "  copy         Copy items" << std::endl;
    std::cout << "  move         Move items" << std::endl;
    std::cout << "  flag         Manage flags" << std::endl;
    std::cout << "  configure    Configure credentials" << std::endl;
    std::cout << "  account      Account management" << std::endl;
    return error.empty() ? 0 : 1;
}

std::vector<std::string> parse_comma_list(const std::string& s) {
    std::vector<std::string> result;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) {
        if (!item.empty()) result.push_back(item);
    }
    return result;
}

} // namespace ia
