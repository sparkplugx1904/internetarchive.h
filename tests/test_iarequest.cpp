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

TEST_CASE("MetadataRequest encodes authenticated form data") {
    json source = {{"metadata", {{"title", "Old"}}}};
    json metadata = {{"title", "New"}};
    MetadataRequest request("POST", "/metadata/test", metadata, {}, source,
                            "metadata", 0, "access&key", "secret=value");

    auto [body, headers] = request.prepare();
    auto content_type = headers.find("Content-Type");

    REQUIRE(content_type != headers.end());
    CHECK(content_type->second == "application/x-www-form-urlencoded");
    CHECK(body.rfind("-patch=%5B", 0) == 0);
    CHECK(body.find("&-target=metadata") != std::string::npos);
    CHECK(body.find("&priority=-5") != std::string::npos);
    CHECK(body.find("&access=access%26key&secret=secret%3Dvalue") != std::string::npos);
}

TEST_CASE("Multi-target MetadataRequest includes credentials") {
    json source = {{"metadata", {{"title", "Old"}}}};
    json metadata = {{"metadata", {{"title", "New"}}}};
    MetadataRequest request("POST", "/metadata/test", metadata, {}, source,
                            "", 0, "access", "secret");

    auto [body, headers] = request.prepare();
    CHECK(body.find("-changes=") != std::string::npos);
    CHECK(body.find("&access=access&secret=secret") != std::string::npos);
}

int main(int argc, char** argv) {
    doctest::Context ctx;
    ctx.applyCommandLine(argc, argv);
    return ctx.run();
}
