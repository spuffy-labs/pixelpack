#include "core/image/scale.hpp"
#include <doctest/doctest.h>
#include <cstdlib>

namespace
{
    [[nodiscard]] pixelpack::Image MakeSolidImage(const int w, const int h, const std::uint8_t red, const std::uint8_t green, const std::uint8_t blue, const std::uint8_t alpha)
    {
        pixelpack::Image image {.w = w, .h = h, .pixels = std::vector<std::uint8_t>(pixelpack::ComputePixelOffset(w, 0, h))};

        for (std::size_t idx {0}; idx < image.pixels.size(); idx += 4)
        {
            image.pixels[idx] = red;
            image.pixels[idx + 1] = green;
            image.pixels[idx + 2] = blue;
            image.pixels[idx + pixelpack::kAlphaChannel] = alpha;
        }

        return image;
    }
}

TEST_CASE("Scale at 100 percent returns the image unchanged")
{
    const auto image {MakeSolidImage(5, 3, 10, 20, 30, 40)};
    CHECK(pixelpack::ScaleImage(image, 100, pixelpack::ScaleMode::lanczos).pixels == image.pixels);
}

TEST_CASE("Scale rounds the new size and never goes below one pixel")
{
    const auto image {MakeSolidImage(10, 10, 1, 2, 3, 255)};
    CHECK(pixelpack::ScaleImage(image, 50, pixelpack::ScaleMode::bilinear).w == 5);
    CHECK(pixelpack::ScaleImage(image, 33, pixelpack::ScaleMode::bilinear).w == 3);
    CHECK(pixelpack::ScaleImage(image, 1, pixelpack::ScaleMode::bilinear).w == 1);
    CHECK(pixelpack::ScaleImage(MakeSolidImage(3, 40, 1, 2, 3, 255), 10, pixelpack::ScaleMode::box).w == 1);
}

TEST_CASE("Scale keeps a solid color with every mode")
{
    const auto image {MakeSolidImage(16, 12, 100, 150, 200, 255)};

    for (const auto &mode : pixelpack::kScaleModes)
    {
        CAPTURE(mode.name);

        const auto scaled {pixelpack::ScaleImage(image, 50, mode.value)};

        REQUIRE(scaled.w == 8);
        REQUIRE(scaled.h == 6);

        for (std::size_t idx {0}; idx < scaled.pixels.size(); idx += 4)
        {
            CHECK(std::abs(scaled.pixels[idx] - 100) <= 1);
            CHECK(std::abs(scaled.pixels[idx + 1] - 150) <= 1);
            CHECK(std::abs(scaled.pixels[idx + 2] - 200) <= 1);
            CHECK(scaled.pixels[idx + 3] == 255);
        }
    }
}

TEST_CASE("Nearest scaling copies existing pixels")
{
    pixelpack::Image image {.w = 4, .h = 1, .pixels = {10, 0, 0, 255, 20, 0, 0, 255, 30, 0, 0, 255, 40, 0, 0, 255}};
    const auto scaled {pixelpack::ScaleImage(image, 50, pixelpack::ScaleMode::nearest)};
    
    REQUIRE(scaled.w == 2);
    CHECK(scaled.pixels[0] == 20);
    CHECK(scaled.pixels[4] == 40);
}

TEST_CASE("Box scaling averages the covered pixels")
{
    pixelpack::Image image {.w = 2, .h = 1, .pixels = {0, 0, 0, 255, 200, 0, 0, 255}};
    const auto scaled {pixelpack::ScaleImage(image, 50, pixelpack::ScaleMode::box)};

    REQUIRE(scaled.w == 1);
    CHECK(std::abs(scaled.pixels[0] - 100) <= 1);
}

TEST_CASE("Scaling does not bleed the color of transparent pixels")
{
    pixelpack::Image image {.w = 2, .h = 1, .pixels = {255, 0, 0, 255, 0, 255, 0, 0}};
    const auto scaled {pixelpack::ScaleImage(image, 50, pixelpack::ScaleMode::box)};

    REQUIRE(scaled.w == 1);
    CHECK(std::abs(scaled.pixels[3] - 128) <= 1);
    CHECK(scaled.pixels[0] == 255);
    CHECK(scaled.pixels[1] == 0);
}

TEST_CASE("A fully transparent image stays transparent")
{
    const auto scaled {pixelpack::ScaleImage(MakeSolidImage(8, 8, 9, 9, 9, 0), 50, pixelpack::ScaleMode::lanczos)};

    for (std::size_t idx {0}; idx < scaled.pixels.size(); idx += 4)
    {
        CHECK(scaled.pixels[idx + 3] == 0);
        CHECK(scaled.pixels[idx] == 0);
    }
}

TEST_CASE("Scale mode names parse back to their values")
{
    for (const auto &option : pixelpack::kScaleModes)
    {
        CHECK(pixelpack::ParseScaleMode(option.name) == option.value);
    }

    CHECK_FALSE(pixelpack::ParseScaleMode("sharp").has_value());
}

TEST_CASE("Scale multiplies the percent by the factor of the sprite")
{
    const auto image {MakeSolidImage(100, 40, 1, 2, 3, 255)};
    const auto scaled {pixelpack::ScaleImage(image, 50, pixelpack::ScaleMode::box, 0.1)};

    CHECK(scaled.w == 5);
    CHECK(scaled.h == 2);
    CHECK(pixelpack::ScaleImage(MakeSolidImage(50, 50, 1, 2, 3, 255), 29, pixelpack::ScaleMode::box).w == 15);
}
