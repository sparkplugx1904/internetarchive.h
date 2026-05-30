#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>
#include <internetarchive/iarequest.h>

using namespace internetarchive;

TEST_CASE("prepare_metadata") {
    json md;
    md["title"] = "Test";
    auto prepared = prepare_metadata(md);
    CHECK(prepared["title"] == "Test");
}

TEST_CASE("prepare_patch") {
    json src;
    src["title"] = "Old";
    json md;
    md["title"] = "New";
    auto patch = prepare_patch(md, src);
    CHECK(patch.is_array());
    CHECK(patch.size() > 0);
}

int main(int argc, char** argv) {
    doctest::Context ctx;
    ctx.applyCommandLine(argc, argv);
    return ctx.run();
}
