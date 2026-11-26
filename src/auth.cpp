#include "internetarchive/auth.h"
#include "internetarchive/exceptions.h"
#include "internetarchive/utils.h"

namespace internetarchive {

httplib::Headers S3Auth::apply(httplib::Headers headers) const {
    if (access_key.empty() && secret_key.empty()) {
        throw AuthenticationError(
            "No access_key or secret_key set! Have you run `ia configure`?");
    }
    if (access_key.empty()) {
        throw AuthenticationError(
            "No access_key set! Have you run `ia configure`?");
    }
    if (secret_key.empty()) {
        throw AuthenticationError(
            "No secret_key set! Have you run `ia configure`?");
    }
    headers.emplace("Authorization", "LOW " + access_key + ":" + secret_key);
    return headers;
}

std::string S3PostAuth::append_to_body(const std::string& body) const {
    std::string result = body;
    result += "&access=" + url_encode(access_key) + "&secret=" + url_encode(secret_key);
    return result;
}

} // namespace internetarchive
