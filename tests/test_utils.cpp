#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest/doctest.h>
#include <internetarchive/utils.h>

using namespace internetarchive;

TEST_CASE("url_encode") {
    CHECK(url_encode("hello") == "hello");
    CHECK(url_encode("hello world") == "hello%20world");
    CHECK(url_encode("a/b") == "a%2Fb");
}

TEST_CASE("flatten_pipe_patterns") {
    auto r = flatten_pipe_patterns("*.jpg|*.xml");
    CHECK(r.size() == 2);
    CHECK(r[0] == "*.jpg");
    CHECK(r[1] == "*.xml");
}

TEST_CASE("fnmatch") {
    CHECK(fnmatch("*.jpg", "photo.jpg"));
    CHECK(fnmatch("*.jpg", "photo.JPG"));
    CHECK(!fnmatch("*.jpg", "photo.png"));
    CHECK(fnmatch("?at", "cat"));
    CHECK(fnmatch("?at", "bat"));
    CHECK(!fnmatch("?at", "chat"));
}

TEST_CASE("is_valid_metadata_key") {
    CHECK(is_valid_metadata_key("title"));
    CHECK(is_valid_metadata_key("collection[0]"));
    CHECK(is_valid_metadata_key("subject.subfield"));
    CHECK(!is_valid_metadata_key("123"));
    CHECK(!is_valid_metadata_key(""));
}

TEST_CASE("norm_filepath") {
    CHECK(norm_filepath("foo/bar") == "/foo/bar");
    CHECK(norm_filepath("foo\\bar") == "/foo/bar");
}

int main(int argc, char** argv) {
    doctest::Context ctx;
    ctx.applyCommandLine(argc, argv);
    return ctx.run();
}
