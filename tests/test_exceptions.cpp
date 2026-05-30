#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>
#include <internetarchive/exceptions.h>

using namespace internetarchive;

TEST_CASE("AuthenticationError") {
    try {
        throw AuthenticationError("test error");
    } catch (const std::exception& e) {
        CHECK(std::string(e.what()) == "test error");
    }
}

TEST_CASE("ItemLocateError") {
    try {
        throw ItemLocateError();
    } catch (const std::exception& e) {
        CHECK(std::string(e.what()) == "Item cannot be located because it is dark or does not exist.");
    }
}

TEST_CASE("InvalidChecksumError") {
    try {
        throw InvalidChecksumError("custom msg");
    } catch (const std::exception& e) {
        CHECK(std::string(e.what()) == "custom msg");
    }
}
