#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>
#include <internetarchive/files.h>
#include <internetarchive/item.h>
#include <internetarchive/session.h>
#include <stdexcept>

using namespace internetarchive;

TEST_CASE("File creation") {
    ArchiveSession s;
    Item item(s, "nasa");
    auto files = item.get_files({}, {"JPEG"});
    if (!files.empty()) {
        auto& f = files[0];
        CHECK(!f.name.empty());
        CHECK(f.identifier == "nasa");
        CHECK(f.format == "JPEG");
    }
}

TEST_CASE("File from nonexistent item") {
    ArchiveSession s;
    Item item(s, "nonexistent_item_xyz_123_test");
    auto files = item.get_files();
    CHECK(files.empty());
}

TEST_CASE("Download rejects paths escaping destination") {
    ArchiveSession s;
    json metadata = {{"metadata", json::object()}, {"files", json::array()}};
    Item item(s, "test-item", metadata);
    File file(item, "../outside.txt");
    CHECK_THROWS_AS(file.download(), std::invalid_argument);
}

int main(int argc, char** argv) {
    doctest::Context ctx;
    ctx.applyCommandLine(argc, argv);
    return ctx.run();
}
