#include "internetarchive/catalog.h"
#include "internetarchive/session.h"
#include "internetarchive/auth.h"
#include "internetarchive/utils.h"

#include <sstream>
#include <algorithm>
#include <regex>

namespace internetarchive {

// ---- CatalogTask ----

CatalogTask::CatalogTask(const json& dict) : task_dict(dict) {
    identifier = dict.value("identifier", "");
    task_id = dict.value("task_id", 0);
    server = dict.value("server", "");
    cmd = dict.value("cmd", "");
    submitter = dict.value("submitter", "");
    submittime = dict.value("submittime", "");
    color = dict.value("color", "");
}

std::string CatalogTask::task_log(const ArchiveSession& session) const {
    auto auth = S3Auth(session.access_key, session.secret_key);

    std::string host = (session.host == "archive.org") ? "catalogd.archive.org" : session.host;
    httplib::Client cli(session.protocol + "//" + host);
    httplib::Params params = {{"task_log", std::to_string(task_id)}};
    auto h = auth.apply({});

    auto res = cli.Get("/services/tasks.php", params, h);
    if (!res || res->status != 200) {
        return "";
    }
    return res->body;
}

// ---- Catalog ----

Catalog::Catalog(ArchiveSession& session, const json& request_kwargs)
    : session(&session), request_kwargs(request_kwargs),
      url(session.protocol + "//" + session.host + "/services/tasks.php") {}

json Catalog::get_summary(const std::string& identifier, const json& params) const {
    httplib::Params hp;
    if (!identifier.empty()) hp.emplace("identifier", identifier);
    hp.emplace("summary", "1");
    hp.emplace("history", "0");
    hp.emplace("catalog", "0");

    auto auth = S3Auth(session->access_key, session->secret_key);
    auto h = auth.apply({});

    httplib::Client cli(session->protocol + "//" + session->host);
    auto res = cli.Get("/services/tasks.php", hp, h);

    if (!res || res->status != 200) {
        return json::object();
    }

    json j = json::parse(res->body, nullptr, false);
    if (j.is_discarded()) return json::object();

    if (j.value("success", false)) {
        return j["value"]["summary"];
    }
    return j;
}

std::vector<CatalogTask> Catalog::get_tasks(const std::string& identifier,
                                             const json& params) const {
    httplib::Params hp;
    if (!identifier.empty()) hp.emplace("identifier", identifier);
    hp.emplace("limit", "0");
    hp.emplace("summary", "0");

    for (auto& [k, v] : params.items()) {
        if (v.is_string())
            hp.emplace(k, v.get<std::string>());
        else
            hp.emplace(k, v.dump());
    }

    auto auth = S3Auth(session->access_key, session->secret_key);
    auto h = auth.apply({});

    httplib::Client cli(session->protocol + "//" + session->host);
    auto res = cli.Get("/services/tasks.php", hp, h);

    std::vector<CatalogTask> tasks;
    if (!res || res->status != 200) return tasks;

    // Parse JSON-lines response
    std::string line;
    std::istringstream stream(res->body);
    while (std::getline(stream, line)) {
        if (line.empty()) continue;
        json j = json::parse(line, nullptr, false);
        if (j.is_discarded()) continue;
        tasks.emplace_back(j);
    }

    // Sort by submittime descending
    std::sort(tasks.begin(), tasks.end(), [](const CatalogTask& a, const CatalogTask& b) {
        return a.submittime > b.submittime;
    });

    return tasks;
}

std::vector<CatalogTask> Catalog::iter_tasks(const json& params) const {
    httplib::Params hp;
    for (auto& [k, v] : params.items()) {
        if (v.is_string())
            hp.emplace(k, v.get<std::string>());
        else
            hp.emplace(k, v.dump());
    }

    auto auth = S3Auth(session->access_key, session->secret_key);
    auto h = auth.apply({});

    std::vector<CatalogTask> results;
    httplib::Client cli(session->protocol + "//" + session->host);

    while (true) {
        auto res = cli.Get("/services/tasks.php", hp, h);
        if (!res || res->status != 200) break;

        json j = json::parse(res->body, nullptr, false);
        if (j.is_discarded()) break;

        auto catalog = j.value("value", json::object()).value("catalog", json::array());
        for (auto& row : catalog) {
            results.emplace_back(row);
        }

        auto history = j.value("value", json::object()).value("history", json::array());
        for (auto& row : history) {
            results.emplace_back(row);
        }

        auto cursor = j.value("value", json::object()).value("cursor", "");
        if (cursor.empty()) break;
        hp.emplace("cursor", cursor);
    }

    return results;
}

httplib::Result Catalog::submit_task(const std::string& identifier,
                                      const std::string& cmd,
                                      const std::string& comment,
                                      int priority,
                                      const json& data,
                                      const httplib::Headers& headers) const {
    json d = data;
    d["cmd"] = cmd;
    d["identifier"] = identifier;

    if (!comment.empty()) {
        if (!d.contains("args")) {
            d["args"] = json::object();
        }
        d["args"]["comment"] = comment;
    }
    if (priority != 0) {
        d["priority"] = priority;
    }

    auto auth = S3Auth(session->access_key, session->secret_key);
    auto h = auth.apply(headers);

    httplib::Client cli(session->protocol + "//" + session->host);
    auto res = cli.Post("/services/tasks.php", h, d.dump(), "application/json");
    return res;
}

json Catalog::get_rate_limit(const std::string& cmd) const {
    httplib::Params hp = {{"rate_limits", "1"}, {"cmd", cmd}};
    auto auth = S3Auth(session->access_key, session->secret_key);
    auto h = auth.apply({});

    httplib::Client cli(session->protocol + "//" + session->host);
    auto res = cli.Get("/services/tasks.php", hp, h);

    if (!res || res->status != 200) return json::object();

    json j = json::parse(res->body, nullptr, false);
    if (j.is_discarded()) return json::object();
    return j;
}

} // namespace internetarchive
