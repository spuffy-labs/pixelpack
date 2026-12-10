#include "core/texture/texture.hpp"
#include "support/test_helpers.hpp"
#include <doctest/doctest.h>

TEST_CASE("DecodeImage reports invalid data")
{
    const std::vector<std::uint8_t> garbage {1, 2, 3, 4, 5};
    CHECK_FALSE(pixelpack::DecodeImage(garbage).has_value());
}

TEST_CASE("ReadImage reads back a written file")
{
    const auto path {std::filesystem::temp_directory_path() / "pixelpack-image-test.png"};
    const auto image {pixelpack::test::MakeImage(4, 4, 77)};

    REQUIRE(pixelpack::WriteTexture(image, path).has_value());
    const auto read {pixelpack::ReadImage(path)};
    std::filesystem::remove(path);

    REQUIRE(read.has_value());
    CHECK(read->pixels == image.pixels);
}

TEST_CASE("ReadImage reports a missing file")
{
    CHECK_FALSE(pixelpack::ReadImage("this-file-does-not-exist.png").has_value());
}
