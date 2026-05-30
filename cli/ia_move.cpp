#include "ia_move.h"
#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <internetarchive/internetarchive.h>
using namespace internetarchive;
namespace fs = std::filesystem;

int run_ia_move(int argc, char* argv[]) {
    if (argc < 4) {
        std::cerr << "Usage: ia move <source_identifier> <dest_identifier> [--format <fmt>] [--glob <pattern>] [--verbose]" << std::endl;
        return 1;
    }

    std::string src_id = argv[2];
    std::string dst_id = argv[3];
    std::vector<std::string> formats;
    std::string glob_pattern;
    bool verbose = false;

    for (int i = 4; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--format" && i + 1 < argc) formats.push_back(argv[++i]);
        else if (arg == "--glob" && i + 1 < argc) glob_pattern = argv[++i];
        else if (arg == "--verbose") verbose = true;
    }

    try {
        auto session = get_session();
        auto src_item = session.get_item(src_id);
        if (!src_item.exists) {
            std::cerr << "Source item '" << src_id << "' does not exist." << std::endl;
            return 1;
        }

        auto dst_item = session.get_item(dst_id);
        auto files = src_item.get_files({}, formats, glob_pattern);
        if (files.empty()) {
            std::cerr << "No matching files to move." << std::endl;
            return 1;
        }

        std::string tmp_dir = fs::temp_directory_path().string() + "/ia_move_" + src_id;
        fs::create_directories(tmp_dir);

        int moved = 0;
        for (auto& f : files) {
            if (verbose) std::cerr << "Moving " << f.name << "..." << std::endl;
            auto dl_res = f.download(tmp_dir + "/" + f.name, false, false, false, false, "", 2, true);
            if (dl_res && dl_res->status == 200) {
                std::string local_file = tmp_dir + "/" + f.name;
                if (fs::exists(local_file)) {
                    int ul_status = dst_item.upload_file(local_file);
                    if (ul_status == 200) {
                        auto del_res = f.delete_file();
                        if (del_res && (del_res->status == 200 || del_res->status == 204)) {
                            moved++;
                            if (verbose) std::cerr << "  moved successfully." << std::endl;
                        }
                    }
                    fs::remove(local_file);
                }
            }
        }

        fs::remove_all(tmp_dir);
        std::cout << "Moved " << moved << " file(s) from " << src_id << " to " << dst_id << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
