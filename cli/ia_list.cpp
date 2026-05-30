#include "ia_list.h"
#include <iostream>
#include <string>
#include <vector>
#include <internetarchive/internetarchive.h>
using namespace internetarchive;

int run_ia_list(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: ia list <collection_identifier> [--max <n>] [--field <name>...]" << std::endl;
        return 1;
    }

    std::string collection = argv[2];
    std::vector<std::string> fields;
    int max_results = 50;

    for (int i = 3; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--field" && i + 1 < argc) fields.push_back(argv[++i]);
        else if (arg == "--max" && i + 1 < argc) max_results = std::stoi(argv[++i]);
    }

    try {
        std::string query = "collection:" + collection;
        auto session = get_session();
        auto search = session.search_items(query, fields);

        int count = 0;
        for (auto& result : search) {
            std::string id = result.value("identifier", "?");
            if (fields.empty()) {
                std::cout << id;
                if (result.contains("title")) {
                    std::cout << " - " << result["title"].get<std::string>();
                }
                std::cout << std::endl;
            } else {
                bool first = true;
                for (auto& f : fields) {
                    if (!first) std::cout << "\t";
                    first = false;
                    if (result.contains(f)) {
                        auto& v = result[f];
                        if (v.is_string()) std::cout << v.get<std::string>();
                        else std::cout << v.dump();
                    }
                }
                std::cout << std::endl;
            }
            count++;
            if (count >= max_results) break;
        }
        if (count == 0) {
            std::cout << "No items found in collection '" << collection << "'." << std::endl;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
