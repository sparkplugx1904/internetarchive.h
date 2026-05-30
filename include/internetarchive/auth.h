#pragma once
#include <string>
#include <httplib.h>

namespace internetarchive {

class S3Auth {
public:
    std::string access_key;
    std::string secret_key;

    S3Auth() = default;
    S3Auth(const std::string& access_key, const std::string& secret_key)
        : access_key(access_key), secret_key(secret_key) {}

    httplib::Headers apply(httplib::Headers headers) const;
};

class S3PostAuth {
public:
    std::string access_key;
    std::string secret_key;

    S3PostAuth() = default;
    S3PostAuth(const std::string& access_key, const std::string& secret_key)
        : access_key(access_key), secret_key(secret_key) {}

    std::string append_to_body(const std::string& body) const;
};

} // namespace internetarchive
