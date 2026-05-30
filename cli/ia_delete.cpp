#include "ia_delete.h"
#include <iostream>
#include <string>
#include <vector>
#include <internetarchive/internetarchive.h>
using namespace internetarchive;

int run_ia_delete(int argc, char* argv[]) {
    if (argc < 4) {
        std::cerr << "Usage: ia delete <identifier> <file1> [file2...] [--format <fmt>] [--glob <pattern>] [--cascade] [--verbose]" << std::endl;
        return 1;
    }

    std::string identifier = argv[2];
    std::vector<std::string> files;
    std::vector<std::string> formats;
    std::string glob_pattern;
    bool cascade = false, verbose = false;

    for (int i = 3; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--format" && i + 1 < argc) formats.push_back(argv[++i]);
        else if (arg == "--glob" && i + 1 < argc) glob_pattern = argv[++i];
        else if (arg == "--cascade") cascade = true;
        else if (arg == "--verbose") verbose = true;
        else if (arg[0] != '-') files.push_back(arg);
    }

    try {
        auto session = get_session();
        auto item = session.get_item(identifier);
        if (!item.exists) {
            std::cerr << "Item '" << identifier << "' does not exist." << std::endl;
            return 1;
        }

        auto results = delete_files(identifier, files, formats, glob_pattern,
                                     cascade, "", "", verbose);
        int success = 0, failed = 0;
        for (auto s : results) {
            if (s == 200 || s == 204) success++;
            else failed++;
        }
        std::cout << "Deleted " << success << " file(s) from " << identifier;
        if (failed > 0) std::cout << ", " << failed << " failed";
        std::cout << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
