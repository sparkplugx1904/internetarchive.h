#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>
#include <internetarchive/internetarchive.h>
#include <iostream>

using namespace internetarchive;

TEST_CASE("get_session") {
    auto s = get_session();
    CHECK(s.protocol == "https:");
    CHECK(s.host == "archive.org");
    CHECK(!s.user_agent.empty());
}

TEST_CASE("get_item known identifier") {
    auto s = get_session();
    auto item = s.get_item("nasa");
    CHECK(item.identifier == "nasa");
    if (item.exists) {
        CHECK(!item.item_metadata.empty());
    }
}

TEST_CASE("get_item nonexistent") {
    auto s = get_session();
    auto item = s.get_item("nonexistent_item_xyz_123_test");
    CHECK(!item.exists);
}

TEST_CASE("get_item nonexistent via free function") {
    auto item = get_item("nonexistent_item_xyz_123_test");
    CHECK(!item.exists);
}

TEST_CASE("configure without credentials") {
    bool threw = false;
    try {
        configure("", "");
    } catch (const std::exception&) {
        threw = true;
    }
    CHECK(threw);
}

int main(int argc, char** argv) {
    doctest::Context ctx;
    ctx.applyCommandLine(argc, argv);
    return ctx.run();
}
