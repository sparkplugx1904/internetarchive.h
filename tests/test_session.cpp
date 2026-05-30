#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>
#include <internetarchive/session.h>

using namespace internetarchive;

TEST_CASE("ArchiveSession creation") {
    ArchiveSession s;
    CHECK(s.protocol == "https:");
    CHECK(s.host == "archive.org");
    CHECK(!s.user_agent.empty());
}

int main(int argc, char** argv) {
    doctest::Context ctx;
    ctx.applyCommandLine(argc, argv);
    return ctx.run();
}
