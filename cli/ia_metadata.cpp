#include "ia_metadata.h"
#include <iostream>
#include <string>
#include <vector>
#include <internetarchive/internetarchive.h>
using namespace internetarchive;

int run_ia_metadata(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: ia metadata <identifier> [--key value ...] [--target <target>] [--append] [--priority <n>]" << std::endl;
        return 1;
    }

    std::string identifier = argv[2];
    json modify_md;
    std::string target;
    bool append = false, show = true;
    int priority = 0;

    for (int i = 3; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--target" && i + 1 < argc) target = argv[++i];
        else if (arg == "--append") append = true;
        else if (arg == "--priority" && i + 1 < argc) priority = std::stoi(argv[++i]);
        else if (arg[0] != '-' && i + 1 < argc) {
            modify_md[arg] = argv[++i];
            show = false;
        }
    }

    try {
        auto session = get_session();
        auto item = session.get_item(identifier);
        if (!item.exists) {
            std::cerr << "Item '" << identifier << "' does not exist." << std::endl;
            return 1;
        }

        if (show) {
            std::cout << item.item_metadata.dump(2) << std::endl;
        } else {
            auto res = item.modify_metadata(modify_md, target, append);
            if (res && res->status == 200) {
                std::cout << "Metadata updated for " << identifier << std::endl;
            } else {
                int code = res ? res->status : -1;
                std::cerr << "Failed to update metadata (HTTP " << code << ")" << std::endl;
                return 1;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
