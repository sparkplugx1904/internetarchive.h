#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>
#include <internetarchive/config.h>
#include <filesystem>
#include <chrono>

using namespace internetarchive;
namespace fs = std::filesystem;

TEST_CASE("get_config default") {
    auto cfg = get_config();
    CHECK(cfg.contains("s3"));
    CHECK(cfg.contains("cookies"));
}

TEST_CASE("write_config_file creates private config in nested directory") {
    auto unique = std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    fs::path root = fs::temp_directory_path() / ("ia-config-test-" + unique);
    fs::path path = root / "nested" / "ia.ini";

    json config = {{"s3", {{"access", "access-key"}, {"secret", "secret-key"}}}};
    CHECK(write_config_file(config, path.string()) == path.string());
    CHECK(fs::exists(path));
#ifndef _WIN32
    auto permissions = fs::status(path).permissions();
    CHECK((permissions & (fs::perms::group_all | fs::perms::others_all)) ==
          fs::perms::none);
#endif

    fs::remove_all(root);
}

int main(int argc, char** argv) {
    doctest::Context ctx;
    ctx.applyCommandLine(argc, argv);
    return ctx.run();
}
