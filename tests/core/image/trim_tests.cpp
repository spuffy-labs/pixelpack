#include "core/image/trim.hpp"
#include "support/test_helpers.hpp"
#include <doctest/doctest.h>

namespace
{
    constexpr std::uint8_t kBlockColor {77};

    [[nodiscard]] pixelpack::Image MakeBlockImage(const int w, const int h, const int left, const int top, const int right, const int bottom, const std::uint8_t alpha)
    {
        auto image {pixelpack::test::MakeImage(w, h, 0)};

        for (int y {top}; y <= bottom; ++y)
        {
            for (int x {left}; x <= right; ++x)
            {
                const auto offset {pixelpack::ComputePixelOffset(w, x, y)};

                image.pixels[offset] = kBlockColor;
                image.pixels[offset + pixelpack::kAlphaChannel] = alpha;
            }
        }

        return image;
    }
}

TEST_CASE("TrimImage crops to the visible pixels plus the margin")
{
    const auto image {MakeBlockImage(10, 8, 3, 2, 5, 4, 255)};
    const auto tight {pixelpack::TrimImage(image, 0, 1)};
    const auto margin {pixelpack::TrimImage(image, 1, 1)};

    CHECK(tight.image.w == 3);
    CHECK(tight.image.h == 3);
    CHECK(tight.offset == pixelpack::Point {.x = 3, .y = 2});
    CHECK(tight.image.pixels[0] == kBlockColor);
    CHECK(margin.image.w == 5);
    CHECK(margin.image.h == 5);
    CHECK(margin.offset == pixelpack::Point {.x = 2, .y = 1});
    CHECK(margin.image.pixels[0] == 0);
}

TEST_CASE("TrimImage never grows past the image")
{
    const auto image {MakeBlockImage(4, 4, 0, 0, 3, 3, 255)};
    const auto trimmed {pixelpack::TrimImage(image, 5, 1)};

    CHECK(trimmed.image.w == 4);
    CHECK(trimmed.image.h == 4);
    CHECK(trimmed.offset == pixelpack::Point {});
}

TEST_CASE("TrimImage ignores pixels below the transparency threshold")
{
    auto image {MakeBlockImage(8, 8, 2, 2, 4, 4, 255)};

    image.pixels[pixelpack::ComputePixelOffset(8, 7, 7) + pixelpack::kAlphaChannel] = 10;

    CHECK(pixelpack::TrimImage(image, 0, 1).image.w == 6);
    CHECK(pixelpack::TrimImage(image, 0, 11).image.w == 3);
    CHECK(pixelpack::TrimImage(image, 0, 10).image.w == 6);
}

TEST_CASE("TrimImage keeps one pixel of a fully transparent image")
{
    const auto trimmed {pixelpack::TrimImage(pixelpack::test::MakeImage(6, 6, 0), 0, 1)};

    CHECK(trimmed.image.w == 1);
    CHECK(trimmed.image.h == 1);
}

TEST_CASE("ValidateTrim checks the margin and the threshold")
{
    CHECK(pixelpack::ValidateTrim({}).has_value());
    CHECK(pixelpack::ValidateTrim({.margin = 0}).has_value());
    CHECK_FALSE(pixelpack::ValidateTrim({.margin = -1}).has_value());
    CHECK_FALSE(pixelpack::ValidateTrim({.margin = pixelpack::kMaxTrimMargin + 1}).has_value());
    CHECK_FALSE(pixelpack::ValidateTrim({.threshold = 0}).has_value());
    CHECK_FALSE(pixelpack::ValidateTrim({.threshold = 256}).has_value());
}

TEST_CASE("Trim mode names parse back to their values")
{
    for (const auto &option : pixelpack::kTrimModes)
    {
        CHECK(pixelpack::ParseTrimMode(option.name) == option.value);
    }

    CHECK_FALSE(pixelpack::ParseTrimMode("crop").has_value());
}
