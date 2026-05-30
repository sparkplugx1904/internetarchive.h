#include "ia_reviews.h"
#include <iostream>
#include <string>
#include <vector>
#include <internetarchive/internetarchive.h>
using namespace internetarchive;

int run_ia_reviews(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: ia reviews <identifier> [--review [title] [body] [--stars <n>]] [--delete] [--index] [--noindex]" << std::endl;
        return 1;
    }

    std::string identifier = argv[2];
    bool do_review = false, do_delete = false, do_index = false, do_noindex = false;
    std::string review_title, review_body;
    int stars = 0;

    for (int i = 3; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--review") do_review = true;
        else if (arg == "--title" && i + 1 < argc) review_title = argv[++i];
        else if (arg == "--body" && i + 1 < argc) review_body = argv[++i];
        else if (arg == "--stars" && i + 1 < argc) stars = std::stoi(argv[++i]);
        else if (arg == "--delete") do_delete = true;
        else if (arg == "--index") do_index = true;
        else if (arg == "--noindex") do_noindex = true;
    }

    try {
        auto session = get_session();
        auto item = session.get_item(identifier);
        if (!item.exists) {
            std::cerr << "Item '" << identifier << "' does not exist." << std::endl;
            return 1;
        }

        httplib::Result res;
        if (do_review) {
            std::string title = review_title.empty() ? "Review" : review_title;
            res = item.review(title, review_body, stars);
        } else if (do_delete) {
            res = item.delete_review();
        } else if (do_index) {
            res = item.index_review();
        } else if (do_noindex) {
            res = item.noindex_review();
        } else {
            res = item.get_review();
        }

        if (res) {
            if (res->status == 200 && !res->body.empty()) {
                std::cout << res->body << std::endl;
            } else if (res->status == 200) {
                std::cout << "Review operation succeeded." << std::endl;
            } else {
                std::cerr << "Review operation failed (HTTP " << res->status << ")" << std::endl;
                return 1;
            }
        } else {
            std::cerr << "Review operation failed (no response)" << std::endl;
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
