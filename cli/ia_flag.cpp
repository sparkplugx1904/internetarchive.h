#include "ia_flag.h"
#include <iostream>
#include <string>
#include <vector>
#include <internetarchive/internetarchive.h>
using namespace internetarchive;

int run_ia_flag(int argc, char* argv[]) {
    if (argc < 4) {
        std::cerr << "Usage: ia flag <identifier> <category> [--add] [--delete] [--user <user>]" << std::endl;
        return 1;
    }

    std::string identifier = argv[2];
    std::string category = argv[3];
    bool do_add = false, do_delete = false;
    std::string user;

    for (int i = 4; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--add") do_add = true;
        else if (arg == "--delete") do_delete = true;
        else if (arg == "--user" && i + 1 < argc) user = argv[++i];
    }

    try {
        auto session = get_session();
        auto item = session.get_item(identifier);
        if (!item.exists) {
            std::cerr << "Item '" << identifier << "' does not exist." << std::endl;
            return 1;
        }

        if (do_add) {
            auto res = item.add_flag(category, user);
            if (res && res->status == 200) {
                std::cout << "Flag '" << category << "' added to " << identifier << std::endl;
            } else {
                int code = res ? res->status : -1;
                std::cerr << "Failed to add flag (HTTP " << code << ")" << std::endl;
                return 1;
            }
        } else if (do_delete) {
            auto res = item.delete_flag(category, user);
            if (res && res->status == 200) {
                std::cout << "Flag '" << category << "' deleted from " << identifier << std::endl;
            } else {
                int code = res ? res->status : -1;
                std::cerr << "Failed to delete flag (HTTP " << code << ")" << std::endl;
                return 1;
            }
        } else {
            auto res = item.get_flags();
            if (res && !res->body.empty()) {
                std::cout << res->body << std::endl;
            } else {
                std::cout << "No flags for " << identifier << std::endl;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
