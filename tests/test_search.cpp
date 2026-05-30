#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>
#include <internetarchive/search.h>
#include <internetarchive/session.h>

using namespace internetarchive;

TEST_CASE("Search creation") {
    ArchiveSession s;
    Search search(s, "collection:nasa");
    CHECK(search.query == "collection:nasa");
}

int main(int argc, char** argv) {
    doctest::Context ctx;
    ctx.applyCommandLine(argc, argv);
    return ctx.run();
}
