#include "ia_tasks.h"
#include <iostream>
#include <string>
#include <vector>
#include <internetarchive/internetarchive.h>
using namespace internetarchive;

int run_ia_tasks(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: ia tasks <identifier> [--summary] [--history] [--pending]" << std::endl;
        return 1;
    }

    std::string identifier = argv[2];
    bool show_summary = false, show_history = false, show_pending = false;

    for (int i = 3; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--summary") show_summary = true;
        else if (arg == "--history") show_history = true;
        else if (arg == "--pending") show_pending = true;
    }

    try {
        auto session = get_session();
        auto item = session.get_item(identifier);
        if (!item.exists) {
            std::cerr << "Item '" << identifier << "' does not exist." << std::endl;
            return 1;
        }

        if (show_summary) {
            auto summary = item.get_task_summary();
            std::cout << summary.dump(2) << std::endl;
        } else if (show_history) {
            auto history = item.get_history();
            for (auto& t : history) {
                std::cout << "[" << t.task_id << "] " << t.cmd
                          << " by " << t.submitter
                          << " (" << t.submittime << ")" << std::endl;
            }
            if (history.empty()) std::cout << "No task history." << std::endl;
        } else if (show_pending) {
            bool pending = item.no_tasks_pending();
            std::cout << (pending ? "No tasks pending." : "Tasks are pending.") << std::endl;
        } else {
            auto tasks = item.get_all_item_tasks();
            for (auto& t : tasks) {
                std::cout << "Task " << t.task_id << ": " << t.cmd
                          << " (" << t.color << ")"
                          << " - " << t.submitter
                          << " [" << t.submittime << "]" << std::endl;
            }
            if (tasks.empty()) std::cout << "No tasks found." << std::endl;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
