#include "core/image/nine_slice.hpp"
#include "support/test_helpers.hpp"
#include <doctest/doctest.h>

namespace
{
    void PaintColumn(pixelpack::Image &image, const int x, const std::uint8_t value) noexcept
    {
        for (int y {0}; y < image.h; ++y)
        {
            image.pixels[pixelpack::ComputePixelOffset(image.w, x, y)] = value;
        }
    }

    void PaintRow(pixelpack::Image &image, const int y, const std::uint8_t value) noexcept
    {
        for (int x {0}; x < image.w; ++x)
        {
            image.pixels[pixelpack::ComputePixelOffset(image.w, x, y)] = value;
        }
    }

    [[nodiscard]] pixelpack::Image MakeFramedImage()
    {
        auto image {pixelpack::test::MakeImage(10, 8, 100)};

        PaintColumn(image, 0, 1);
        PaintColumn(image, 1, 2);
        PaintColumn(image, 9, 3);
        PaintRow(image, 0, 4);
        PaintRow(image, 6, 5);
        PaintRow(image, 7, 6);
        return image;
    }
}

TEST_CASE("DetectNineSlice finds the longest repeating middle")
{
    const auto insets {pixelpack::DetectNineSlice(MakeFramedImage())};

    REQUIRE(insets.has_value());
    CHECK(*insets == pixelpack::Insets {.left = 2, .top = 1, .right = 1, .bottom = 2});

    auto noise {pixelpack::test::MakeImage(3, 3, 0)};

    for (int x {0}; x < 3; ++x)
    {
        PaintColumn(noise, x, static_cast<std::uint8_t>(x * 40));
    }

    for (int y {0}; y < 3; ++y)
    {
        noise.pixels[pixelpack::ComputePixelOffset(3, 0, y) + 1] = static_cast<std::uint8_t>(y * 40);
    }

    CHECK_FALSE(pixelpack::DetectNineSlice(noise).has_value());
    CHECK(pixelpack::MakeDefaultNineSlice(noise).borders == pixelpack::Insets {.left = 1, .top = 1, .right = 1, .bottom = 1});
}

TEST_CASE("CompressNineSlice shrinks stretched middles and keeps the borders")
{
    const auto image {MakeFramedImage()};
    const pixelpack::NineSlice slice {.middleW = 1, .middleH = 1, .borders = {.left = 2, .top = 1, .right = 1, .bottom = 2}};

    const auto compressed {pixelpack::CompressNineSlice(image, slice)};

    CHECK(compressed.w == 4);
    CHECK(compressed.h == 4);
    CHECK(compressed.pixels[pixelpack::ComputePixelOffset(4, 3, 1)] == 3);
    CHECK(compressed.pixels[pixelpack::ComputePixelOffset(4, 2, 3)] == 6);
    CHECK(pixelpack::ComputeMaxDifference(image, pixelpack::ExpandNineSlice(compressed, slice, 10, 8, true)) == 0);

    auto tiled {slice};
    tiled.fillX = pixelpack::SliceFill::tile;
    CHECK(pixelpack::CompressNineSlice(image, tiled).w == 10);
    CHECK(pixelpack::CompressNineSlice(image, {.middleW = 9, .borders = slice.borders}).w == 10);
}

TEST_CASE("ExpandNineSlice measures how far a shrunk gradient drifts")
{
    auto gradient {pixelpack::test::MakeImage(66, 1, 255)};

    for (int x {0}; x < 66; ++x)
    {
        gradient.pixels[pixelpack::ComputePixelOffset(66, x, 0)] = static_cast<std::uint8_t>(x * 3);
    }

    const pixelpack::NineSlice slice {.middleW = 16, .borders = {.left = 1, .right = 1}};
    const auto compressed {pixelpack::CompressNineSlice(gradient, slice)};
    const auto smooth {pixelpack::ComputeMaxDifference(gradient, pixelpack::ExpandNineSlice(compressed, slice, 66, 1, true))};
    const auto sharp {pixelpack::ComputeMaxDifference(gradient, pixelpack::ExpandNineSlice(compressed, slice, 66, 1, false))};

    CHECK(compressed.w == 18);
    CHECK(smooth <= 5);
    CHECK(sharp >= smooth);
}

TEST_CASE("FitNineSliceMiddle finds the smallest middle within the tolerance")
{
    auto gradient {pixelpack::test::MakeImage(66, 4, 255)};

    for (int y {0}; y < 4; ++y)
    {
        for (int x {0}; x < 66; ++x)
        {
            gradient.pixels[pixelpack::ComputePixelOffset(66, x, y)] = static_cast<std::uint8_t>(x * 3);
        }
    }

    const pixelpack::NineSlice slice {.borders = {.left = 1, .top = 1, .right = 1, .bottom = 1}};
    const auto fit {pixelpack::FitNineSliceMiddle(gradient, slice, pixelpack::kInvisibleDifference, true)};

    CHECK(fit.middleW > 1);
    CHECK(fit.middleW < 64);
    CHECK(fit.middleH == 1);
    CHECK(pixelpack::ComputeMaxDifference(gradient, pixelpack::ExpandNineSlice(pixelpack::CompressNineSlice(gradient, fit), fit, 66, 4, true)) <= pixelpack::kInvisibleDifference);

    auto lossless {slice};
    lossless.fillY = pixelpack::SliceFill::tile;
    CHECK(pixelpack::FitNineSliceMiddle(gradient, lossless, 0, true).middleH == 0);
}

TEST_CASE("ScaleNineSlice rounds the borders and keeps them inside the image")
{
    const pixelpack::NineSlice slice {.borders = {.left = 3, .top = 5, .right = 7, .bottom = 5}, .padding = {.left = 4}};

    auto withMiddle {slice};
    withMiddle.middleW = 1;
    withMiddle.middleH = 6;
    const auto half {pixelpack::ScaleNineSlice(withMiddle, 10, 10, 5, 5)};

    CHECK(half.borders == pixelpack::Insets {.left = 2, .top = 3, .right = 3, .bottom = 2});
    CHECK(half.padding.left == 2);
    CHECK(half.middleW == 1);
    CHECK(half.middleH == 3);
}

TEST_CASE("ValidateNineSlice rejects negative or oversized borders")
{
    CHECK(pixelpack::ValidateNineSlice({.borders = {.left = 4, .right = 4}}, 8, 8).has_value());
    CHECK_FALSE(pixelpack::ValidateNineSlice({.borders = {.left = 5, .right = 4}}, 8, 8).has_value());
    CHECK_FALSE(pixelpack::ValidateNineSlice({.padding = {.top = 6, .bottom = 3}}, 8, 8).has_value());
    CHECK_FALSE(pixelpack::ValidateNineSlice({.borders = {.top = -1}}).has_value());
    CHECK_FALSE(pixelpack::ValidateNineSlice({.middleW = -1}).has_value());
}

TEST_CASE("MakeSliceSpans lays out the borders and fills the middle")
{
    using pixelpack::SliceSpan;

    CHECK(pixelpack::MakeSliceSpans(10, 2, 3, 20, pixelpack::SliceFill::stretch) == std::vector<SliceSpan> {{0, 2, 0, 2}, {2, 15, 2, 5}, {17, 3, 7, 3}});
    CHECK(pixelpack::MakeSliceSpans(10, 2, 3, 17, pixelpack::SliceFill::tile) == std::vector<SliceSpan> {{0, 2, 0, 2}, {2, 5, 2, 5}, {7, 5, 2, 5}, {12, 2, 2, 2}, {14, 3, 7, 3}});
    CHECK(pixelpack::MakeSliceSpans(10, 2, 3, 17, pixelpack::SliceFill::tileFit) == std::vector<SliceSpan> {{0, 2, 0, 2}, {2, 6, 2, 5}, {8, 6, 2, 5}, {14, 3, 7, 3}});
    CHECK(pixelpack::MakeSliceSpans(10, 2, 2, 2, pixelpack::SliceFill::stretch) == std::vector<SliceSpan> {{0, 1, 0, 2}, {1, 1, 8, 2}});
}
