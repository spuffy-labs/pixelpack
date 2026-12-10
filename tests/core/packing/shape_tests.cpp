#include "core/packing/shape.hpp"
#include "support/test_helpers.hpp"
#include <doctest/doctest.h>
#include <algorithm>

namespace
{
    [[nodiscard]] bool HasPoint(const std::vector<pixelpack::Point> &hull, const pixelpack::Point &point)
    {
        return std::ranges::contains(hull, point);
    }

    [[nodiscard]] pixelpack::Image MakeBlankImage(const int w, const int h)
    {
        return pixelpack::test::MakeImage(w, h, 0);
    }

    void PaintPixel(pixelpack::Image &image, const int x, const int y) noexcept
    {
        image.pixels[pixelpack::ComputePixelOffset(image.w, x, y) + pixelpack::kAlphaChannel] = 255;
    }
}

TEST_CASE("ConvexHull of a fully transparent image is its rectangle")
{
    const auto hull {pixelpack::ComputeConvexHull(MakeBlankImage(4, 3))};

    REQUIRE(hull.size() == 4);
    CHECK(HasPoint(hull, {.x = 0, .y = 0}));
    CHECK(HasPoint(hull, {.x = 4, .y = 3}));
}

TEST_CASE("ConvexHull of one pixel is the corners of that pixel")
{
    auto image {MakeBlankImage(5, 5)};
    PaintPixel(image, 2, 1);

    const auto hull {pixelpack::ComputeConvexHull(image)};

    REQUIRE(hull.size() == 4);
    CHECK(HasPoint(hull, {.x = 2, .y = 1}));
    CHECK(HasPoint(hull, {.x = 3, .y = 1}));
    CHECK(HasPoint(hull, {.x = 3, .y = 2}));
    CHECK(HasPoint(hull, {.x = 2, .y = 2}));
}

TEST_CASE("ConvexHull of a diagonal covers every opaque pixel")
{
    auto image {MakeBlankImage(4, 4)};

    for (int idx {0}; idx < 4; ++idx)
    {
        PaintPixel(image, idx, idx);
    }

    const auto hull {pixelpack::ComputeConvexHull(image)};
    const auto extents {pixelpack::ComputeColumnExtents(hull, 4)};

    CHECK(hull.size() >= 4);

    for (int idx {0}; idx < 4; ++idx)
    {
        const auto &extent {extents[static_cast<std::size_t>(idx)]};

        REQUIRE_FALSE(extent.IsEmpty());
        CHECK(extent.start <= idx);
        CHECK(extent.end >= idx + 1);
    }
}

TEST_CASE("ColumnExtents and RowExtents follow a triangle")
{
    const std::vector<pixelpack::Point> triangle {{.x = 0, .y = 0}, {.x = 4, .y = 4}, {.x = 0, .y = 4}};
    const auto columns {pixelpack::ComputeColumnExtents(triangle, 4)};
    const auto rows {pixelpack::ComputeRowExtents(triangle, 4)};

    CHECK(columns[0].start == 0);
    CHECK(columns[3].start == 3);
    CHECK(columns[3].end == 4);
    CHECK(rows[0].start == 0);
    CHECK(rows[0].end == 1);
    CHECK(rows[3].end == 4);
}

TEST_CASE("ColumnExtents reports columns outside of the outline as empty")
{
    const std::vector<pixelpack::Point> box {{.x = 1, .y = 0}, {.x = 3, .y = 0}, {.x = 3, .y = 2}, {.x = 1, .y = 2}};
    const auto columns {pixelpack::ComputeColumnExtents(box, 5)};

    CHECK(columns[0].IsEmpty());
    CHECK_FALSE(columns[1].IsEmpty());
    CHECK_FALSE(columns[2].IsEmpty());
    CHECK(columns[3].IsEmpty());
    CHECK(columns[4].IsEmpty());
}
