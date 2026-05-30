#pragma once
#include <string>
#include <vector>
#include <optional>
#include <nlohmann/json.hpp>
#include <httplib.h>

using json = nlohmann::json;

namespace internetarchive {

class ArchiveSession;

class Account {
public:
    bool locked = false;
    bool verified = false;
    std::string email;
    std::string canonical_email;
    std::string itemname;
    std::string screenname;
    std::vector<std::string> notifications;
    bool has_disability_access = false;
    std::string lastlogin;
    std::string createdate;

    Account() = default;

    static Account from_json(const json& data, ArchiveSession* session = nullptr);
    static Account from_account_lookup(const std::string& identifier_type,
                                        const std::string& identifier,
                                        ArchiveSession* session = nullptr);

    httplib::Result lock(const std::string& comment = "",
                          ArchiveSession* session = nullptr) const;
    httplib::Result unlock(const std::string& comment = "",
                            ArchiveSession* session = nullptr) const;

    json to_json() const;

private:
    ArchiveSession* session_ = nullptr;
};

} // namespace internetarchive
