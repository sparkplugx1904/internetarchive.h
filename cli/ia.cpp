#include <iostream>
#include <string>
#include <vector>

#include <internetarchive/internetarchive.h>

#include "ia_download.h"
#include "ia_upload.h"
#include "ia_metadata.h"
#include "ia_delete.h"
#include "ia_search.h"
#include "ia_list.h"
#include "ia_tasks.h"
#include "ia_reviews.h"
#include "ia_copy.h"
#include "ia_move.h"
#include "ia_flag.h"
#include "ia_configure.h"
#include "ia_account.h"
#include "ia_simplelists.h"

using namespace internetarchive;

static void print_version() {
    std::cout << "ia (cppinternetarchive) " INTERNETARCHIVE_VERSION << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: ia <command> [options]" << std::endl;
        std::cerr << "Try 'ia help' for more information." << std::endl;
        return 1;
    }

    std::string cmd = argv[1];

    if (cmd == "help" || cmd == "--help" || cmd == "-h") {
        std::cout << "ia - Internet Archive command-line tool" << std::endl;
        std::cout << "Version: " INTERNETARCHIVE_VERSION << std::endl;
        std::cout << std::endl;
        std::cout << "Usage: ia <command> [options]" << std::endl;
        std::cout << std::endl;
        std::cout << "Commands:" << std::endl;
        std::cout << "  download     Download files from an item" << std::endl;
        std::cout << "  upload       Upload files to an item" << std::endl;
        std::cout << "  metadata     View or modify item metadata" << std::endl;
        std::cout << "  delete       Delete files from an item" << std::endl;
        std::cout << "  search       Search for items" << std::endl;
        std::cout << "  list         List items in a collection" << std::endl;
        std::cout << "  tasks        View item tasks" << std::endl;
        std::cout << "  reviews      Manage reviews" << std::endl;
        std::cout << "  copy         Copy files between items" << std::endl;
        std::cout << "  move         Move files between items" << std::endl;
        std::cout << "  flag         Manage item flags" << std::endl;
        std::cout << "  configure    Configure Archive.org credentials" << std::endl;
        std::cout << "  account      Account management (admin)" << std::endl;
        std::cout << "  simplelists  Manage simple lists" << std::endl;
        std::cout << "  version      Show version" << std::endl;
        return 0;
    }

    if (cmd == "version" || cmd == "--version") {
        print_version();
        return 0;
    }

    if (cmd == "download")  return run_ia_download(argc, argv);
    if (cmd == "upload")    return run_ia_upload(argc, argv);
    if (cmd == "metadata")  return run_ia_metadata(argc, argv);
    if (cmd == "delete")    return run_ia_delete(argc, argv);
    if (cmd == "search")    return run_ia_search(argc, argv);
    if (cmd == "list")      return run_ia_list(argc, argv);
    if (cmd == "tasks")     return run_ia_tasks(argc, argv);
    if (cmd == "reviews")   return run_ia_reviews(argc, argv);
    if (cmd == "copy")      return run_ia_copy(argc, argv);
    if (cmd == "move")      return run_ia_move(argc, argv);
    if (cmd == "flag")      return run_ia_flag(argc, argv);
    if (cmd == "configure") return run_ia_configure(argc, argv);
    if (cmd == "account")   return run_ia_account(argc, argv);
    if (cmd == "simplelists") return run_ia_simplelists(argc, argv);

    std::cerr << "Unknown command: " << cmd << std::endl;
    std::cerr << "Try 'ia help' for more information." << std::endl;
    return 1;
}
