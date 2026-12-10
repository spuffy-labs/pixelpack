#include "core/image/transform.hpp"
#include <doctest/doctest.h>

namespace
{
    [[nodiscard]] int GetValueAt(const pixelpack::Image &image, const int x, const int y) noexcept
    {
        return image.pixels[pixelpack::ComputePixelOffset(image.w, x, y)];
    }

    [[nodiscard]] pixelpack::Image MakeNumberedImage(const int w, const int h)
    {
        pixelpack::Image image {.w = w, .h = h, .pixels = std::vector<std::uint8_t>(pixelpack::ComputePixelOffset(w, 0, h), 0)};

        for (int idx {0}; idx < w * h; ++idx)
        {
            const auto offset {static_cast<std::size_t>(idx) * 4};

            image.pixels[offset] = static_cast<std::uint8_t>(idx + 1);
            image.pixels[offset + pixelpack::kAlphaChannel] = 255;
        }

        return image;
    }
}

TEST_CASE("Apply flips horizontally and vertically")
{
    const auto image {MakeNumberedImage(3, 2)};
    const auto flippedX {pixelpack::ApplyTransform(image, {.turns = 0, .isFlipped = true})};
    const auto flippedY {pixelpack::ApplyTransform(image, {.turns = 2, .isFlipped = true})};

    CHECK(GetValueAt(flippedX, 0, 0) == 3);
    CHECK(GetValueAt(flippedX, 2, 1) == 4);
    CHECK(GetValueAt(flippedY, 0, 0) == 4);
    CHECK(GetValueAt(flippedY, 2, 1) == 3);
}

TEST_CASE("Apply rotates clockwise")
{
    const auto image {MakeNumberedImage(3, 2)};
    const auto turned {pixelpack::ApplyTransform(image, {.turns = 1, .isFlipped = false})};

    REQUIRE(turned.w == 2);
    REQUIRE(turned.h == 3);
    CHECK(GetValueAt(turned, 0, 0) == 4);
    CHECK(GetValueAt(turned, 1, 0) == 1);
    CHECK(GetValueAt(turned, 0, 2) == 6);
    CHECK(GetValueAt(turned, 1, 2) == 3);
}

TEST_CASE("Four quarter turns give the original image")
{
    const auto image {MakeNumberedImage(5, 3)};
    auto turned {image};

    for (int idx {0}; idx < 4; ++idx)
    {
        turned = pixelpack::ApplyTransform(turned, {.turns = 1, .isFlipped = false});
    }

    CHECK(turned.pixels == image.pixels);
}

TEST_CASE("Every transform maps pixels and corner points consistently")
{
    const auto image {MakeNumberedImage(5, 3)};

    for (const auto &transform : pixelpack::kTransforms)
    {
        const auto result {pixelpack::ApplyTransform(image, transform)};

        for (int y {0}; y < image.h; ++y)
        {
            for (int x {0}; x < image.w; ++x)
            {
                const auto target {pixelpack::MapPoint(transform, {.x = x, .y = y}, image.w, image.h, 1)};

                REQUIRE(GetValueAt(result, target.x, target.y) == GetValueAt(image, x, y));
            }
        }

        const auto corner {pixelpack::MapPoint(transform, {.x = 0, .y = 0}, image.w, image.h, 0)};

        CHECK(corner.x >= 0);
        CHECK(corner.x <= result.w);
        CHECK(corner.y >= 0);
        CHECK(corner.y <= result.h);
    }
}
