#include "ia_upload.h"
#include "cli_utils.h"
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <internetarchive/internetarchive.h>
using namespace internetarchive;

int run_ia_upload(int argc, char* argv[]) {
    if (argc < 4) {
        std::cerr << "Usage: ia upload <identifier> <file1> [file2...] [--metadata key=val,...] [--verbose] [--queue-derive] [--no-derive] [--retries <n>]" << std::endl;
        return 1;
    }

    std::string identifier = argv[2];
    std::vector<std::string> files;
    json metadata;
    bool verbose = false, queue_derive = true;
    int retries = 0;

    for (int i = 3; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--metadata" && i + 1 < argc) {
            std::string md = argv[++i];
            auto parts = ia::parse_comma_list(md);
            for (auto& p : parts) {
                auto eq = p.find('=');
                if (eq != std::string::npos) {
                    metadata[p.substr(0, eq)] = p.substr(eq + 1);
                }
            }
        } else if (arg == "--verbose") verbose = true;
        else if (arg == "--no-derive") queue_derive = false;
        else if (arg == "--retries" && i + 1 < argc) retries = std::stoi(argv[++i]);
        else if (arg[0] != '-') {
            files.push_back(arg);
        }
    }

    if (files.empty()) {
        std::cerr << "No files specified for upload." << std::endl;
        return 1;
    }

    try {
        auto session = get_session();
        auto item = session.get_item(identifier);

        auto results = item.upload(files, metadata, {}, "", "", queue_derive,
                                    verbose, false, false, false, retries);
        int success = 0, failed = 0;
        for (auto s : results) {
            if (s == 200) success++;
            else failed++;
        }
        std::cout << "Uploaded " << success << " file(s) to " << identifier;
        if (failed > 0) std::cout << ", " << failed << " failed";
        std::cout << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
