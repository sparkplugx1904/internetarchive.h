#include "ia_account.h"
#include <iostream>
#include <string>
#include <vector>
#include <internetarchive/internetarchive.h>
using namespace internetarchive;

int run_ia_account(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: ia account <command> [options]" << std::endl;
        std::cerr << "Commands:" << std::endl;
        std::cerr << "  whoami      Show current user info" << std::endl;
        return 1;
    }

    std::string cmd = argv[2];

    if (cmd == "whoami") {
        try {
            auto session = get_session();
            auto info = get_user_info(session.access_key, session.secret_key);
            if (info.empty() || info.is_discarded()) {
                std::cout << "Not logged in or unable to fetch user info." << std::endl;
                return 1;
            }
            std::cout << info.dump(2) << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "Error: " << e.what() << std::endl;
            return 1;
        }
    } else {
        std::cerr << "Unknown account command: " << cmd << std::endl;
        return 1;
    }
    return 0;
}
