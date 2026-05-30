#include "ia_download.h"
#include <iostream>
#include <string>
#include <vector>
#include <internetarchive/internetarchive.h>
using namespace internetarchive;

int run_ia_download(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: ia download <identifier> [--format <fmt>] [--glob <pattern>] [--destdir <dir>] [--dry-run] [--verbose] [--retries <n>]" << std::endl;
        return 1;
    }

    std::string identifier = argv[2];
    std::vector<std::string> formats;
    std::string glob_pattern;
    std::string destdir;
    bool dry_run = false, verbose = false, checksum = false;
    int retries = 2;

    for (int i = 3; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--format" && i + 1 < argc) formats.push_back(argv[++i]);
        else if (arg == "--glob" && i + 1 < argc) glob_pattern = argv[++i];
        else if (arg == "--destdir" && i + 1 < argc) destdir = argv[++i];
        else if (arg == "--dry-run") dry_run = true;
        else if (arg == "--verbose") verbose = true;
        else if (arg == "--checksum") checksum = true;
        else if (arg == "--retries" && i + 1 < argc) retries = std::stoi(argv[++i]);
    }

    try {
        auto session = get_session();
        auto item = session.get_item(identifier);
        if (!item.exists) {
            std::cerr << "Item '" << identifier << "' does not exist." << std::endl;
            return 1;
        }

        auto results = item.download({}, formats, glob_pattern, "", dry_run,
                                      verbose, false, checksum, false, destdir,
                                      false, retries, false, false, false);
        int success = 0, failed = 0;
        for (auto s : results) {
            if (s == 200) success++;
            else if (s != -2) failed++;
        }
        std::cout << "Downloaded " << success << " file(s)";
        if (failed > 0) std::cout << ", " << failed << " failed";
        std::cout << " from " << identifier << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
