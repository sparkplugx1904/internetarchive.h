#pragma once
#include <stdexcept>
#include <string>

namespace internetarchive {

class AuthenticationError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class ItemLocateError : public std::runtime_error {
public:
    ItemLocateError()
        : std::runtime_error("Item cannot be located because it is dark or does not exist.") {}
    explicit ItemLocateError(const std::string& msg) : std::runtime_error(msg) {}
};

class InvalidChecksumError : public std::runtime_error {
public:
    InvalidChecksumError()
        : std::runtime_error("File corrupt, checksums do not match.") {}
    explicit InvalidChecksumError(const std::string& msg) : std::runtime_error(msg) {}
};

class AccountAPIError : public std::runtime_error {
public:
    AccountAPIError(const std::string& message)
        : std::runtime_error(message) {}
};

class DirectoryTraversalError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class InvalidIdentifierError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class IABaseError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

} // namespace internetarchive
