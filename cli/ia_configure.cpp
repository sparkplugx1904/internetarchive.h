#include "ia_configure.h"
#include <iostream>
#include <string>
#include <internetarchive/internetarchive.h>
using namespace internetarchive;

int run_ia_configure(int argc, char* argv[]) {
    std::string username, password, host = "archive.org";

    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--user" && i + 1 < argc) username = argv[++i];
        else if (arg == "--password" && i + 1 < argc) password = argv[++i];
        else if (arg == "--host" && i + 1 < argc) host = argv[++i];
    }

    if (username.empty()) {
        std::cerr << "Usage: ia configure --user <username> --password <password> [--host archive.org]" << std::endl;
        return 1;
    }

    try {
        auto config_path = configure(username, password, "", host);
        std::cout << "Configuration written to: " << config_path << std::endl;
        std::cout << "You can now use 'ia' commands to interact with archive.org." << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
