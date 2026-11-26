#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>
#include <internetarchive/session.h>
#include <stdexcept>

using namespace internetarchive;

TEST_CASE("ArchiveSession creation") {
    ArchiveSession s;
    CHECK(s.protocol == "https:");
    CHECK(s.host == "archive.org");
    CHECK(!s.user_agent.empty());
}

TEST_CASE("ArchiveSession rejects hosts outside archive.org") {
    json config = {{"general", {{"host", "archive.org.attacker.example"}}}};
    CHECK_THROWS_AS(ArchiveSession{config}, std::invalid_argument);
}

TEST_CASE("ArchiveSession accepts archive.org subdomains") {
    json config = {{"general", {{"host", "api.archive.org"}}}};
    ArchiveSession s(config);
    CHECK(s.host == "api.archive.org");
}

TEST_CASE("ArchiveSession rejects credentials over HTTP") {
    json config = {
        {"general", {{"secure", false}}},
        {"s3", {{"access", "access-key"}, {"secret", "secret-key"}}}
    };
    CHECK_THROWS_AS(ArchiveSession{config}, std::invalid_argument);
}

int main(int argc, char** argv) {
    doctest::Context ctx;
    ctx.applyCommandLine(argc, argv);
    return ctx.run();
}
