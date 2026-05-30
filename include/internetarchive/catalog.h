#pragma once
#include <string>
#include <vector>
#include <set>
#include <nlohmann/json.hpp>
#include <httplib.h>

using json = nlohmann::json;

namespace internetarchive {

class ArchiveSession;

struct CatalogTask {
    json task_dict;
    std::string identifier;
    int task_id = 0;
    std::string server;
    std::string cmd;
    std::string submitter;
    std::string submittime;
    std::string color;

    CatalogTask() = default;
    explicit CatalogTask(const json& dict);

    std::string task_log(const ArchiveSession& session) const;
    json to_json() const { return task_dict; }

    bool operator<(const CatalogTask& other) const { return task_id < other.task_id; }
    bool operator==(const CatalogTask& other) const { return task_id == other.task_id; }
};

class Catalog {
public:
    Catalog(ArchiveSession& session, const json& request_kwargs = {});

    json get_summary(const std::string& identifier = "",
                     const json& params = {}) const;

    std::vector<CatalogTask> get_tasks(const std::string& identifier = "",
                                        const json& params = {}) const;

    std::vector<CatalogTask> iter_tasks(const json& params = {}) const;

    httplib::Result submit_task(const std::string& identifier,
                                 const std::string& cmd,
                                 const std::string& comment = "",
                                 int priority = 0,
                                 const json& data = {},
                                 const httplib::Headers& headers = {}) const;

    json get_rate_limit(const std::string& cmd = "derive.php") const;

    ArchiveSession* session;
    json request_kwargs;
    std::string url;
};

} // namespace internetarchive
