#include "core/version.hpp"
#include <doctest/doctest.h>
#include <string_view>

using pixelpack::IsNewerVersion;
using pixelpack::ParseReleaseVersion;

TEST_CASE("GetVersion returns a non-empty version")
{
    CHECK_FALSE(pixelpack::GetVersion().empty());
}

TEST_CASE("IsNewerVersion compares the numbers, not the text")
{
    CHECK(IsNewerVersion("0.2.1", "0.2.0"));
    CHECK(IsNewerVersion("0.10.0", "0.9.9"));
    CHECK(IsNewerVersion("1.0.0", "0.99.99"));
    CHECK_FALSE(IsNewerVersion("0.2.0", "0.2.0"));
    CHECK_FALSE(IsNewerVersion("0.9.9", "0.10.0"));
}

TEST_CASE("IsNewerVersion ignores versions it cannot read")
{
    for (const std::string_view text : {"", "1", "1.2", "1.2.", "1.2.3.4", "1.2.3-rc1", "1.-2.3", "a.b.c", "99999999999.0.0"})
    {
        CAPTURE(text);
        CHECK_FALSE(IsNewerVersion(text, "0.0.0"));
    }
}

TEST_CASE("ParseReleaseVersion reads the tag of a GitHub release")
{
    CHECK(ParseReleaseVersion(R"({"name": "PixelPack v0.3.0", "tag_name": "v0.3.0"})") == "0.3.0");
    CHECK(ParseReleaseVersion(R"({"tag_name": "1.20.3"})") == "1.20.3");
}

TEST_CASE("ParseReleaseVersion rejects an answer without a valid tag")
{
    for (const std::string_view json : {"", "<html></html>", "[]", "null", "{}", R"({"tag_name": 3})", R"({"tag_name": null})", R"({"tag_name": "nightly"})", R"({"tag_name": "v1.2.3\nrm"})"})
    {
        CAPTURE(json);
        CHECK_FALSE(ParseReleaseVersion(json).has_value());
    }
}
