#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>
#include <internetarchive/config.h>

using namespace internetarchive;

TEST_CASE("get_config default") {
    auto cfg = get_config();
    CHECK(cfg.contains("s3"));
    CHECK(cfg.contains("cookies"));
}

int main(int argc, char** argv) {
    doctest::Context ctx;
    ctx.applyCommandLine(argc, argv);
    return ctx.run();
}
