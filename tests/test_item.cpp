#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>
#include <internetarchive/item.h>
#include <internetarchive/session.h>
#include <internetarchive/files.h>

using namespace internetarchive;

TEST_CASE("Item creation with known identifier") {
    ArchiveSession s;
    Item item(s, "nasa");
    CHECK(item.identifier == "nasa");
}

TEST_CASE("Item default constructor") {
    Item item;
    CHECK(item.identifier.empty());
    CHECK(!item.exists);
}

TEST_CASE("Item get_files") {
    ArchiveSession s;
    Item item(s, "nasa");
    auto files = item.get_files();
    if (!files.empty()) {
        CHECK(!files[0].name.empty());
    }
}

TEST_CASE("Item URLs") {
    ArchiveSession s;
    Item item(s, "nasa");
    CHECK(!item.urls.details.empty());
    CHECK(item.urls.details.find("nasa") != std::string::npos);
}

TEST_CASE("Nonexistent item") {
    ArchiveSession s;
    Item item(s, "nonexistent_item_xyz_123_test");
    CHECK(!item.exists);
}

int main(int argc, char** argv) {
    doctest::Context ctx;
    ctx.applyCommandLine(argc, argv);
    return ctx.run();
}
