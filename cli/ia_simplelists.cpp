#include "ia_simplelists.h"
#include <iostream>
#include <string>
#include <vector>
#include <internetarchive/internetarchive.h>
using namespace internetarchive;

int run_ia_simplelists(int argc, char* argv[]) {
    if (argc < 5) {
        std::cerr << "Usage: ia simplelists <identifier> <parent> <list_name> [--remove]" << std::endl;
        std::cerr << "  Remove an item from a simple list." << std::endl;
        return 1;
    }

    std::string identifier = argv[2];
    std::string parent = argv[3];
    std::string list_name = argv[4];
    bool do_remove = false;

    for (int i = 5; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--remove") do_remove = true;
    }

    try {
        auto session = get_session();
        auto item = session.get_item(identifier);
        if (!item.exists) {
            std::cerr << "Item '" << identifier << "' does not exist." << std::endl;
            return 1;
        }

        if (do_remove) {
            auto res = item.remove_from_simplelist(parent, list_name);
            if (res && res->status == 200) {
                std::cout << "Removed " << identifier << " from list '" << list_name << "'." << std::endl;
            } else {
                int code = res ? res->status : -1;
                std::cerr << "Failed to remove from list (HTTP " << code << ")" << std::endl;
                return 1;
            }
        } else {
            std::cerr << "No action specified. Use --remove to remove from a simple list." << std::endl;
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
