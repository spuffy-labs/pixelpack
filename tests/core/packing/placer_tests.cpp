#include "support/layout_checks.hpp"
#include <doctest/doctest.h>

namespace
{
    using pixelpack::PackSettings;

    using pixelpack::Size;

    using pixelpack::test::IsValidLayout;

    using pixelpack::test::MakeManySizes;
}

TEST_CASE("Every placing method produces a valid layout")
{
    const auto sizes {MakeManySizes()};

    for (const auto &method : pixelpack::kPlacingMethods)
    {
        for (const auto padding : {0, 2})
        {
            CAPTURE(method.name);
            CAPTURE(padding);

            const auto result {pixelpack::Pack(sizes, PackSettings {.maxW = 512, .maxH = 512, .padding = padding, .method = method.value})};

            REQUIRE(result.has_value());
            CHECK(result->sheets.size() == 1);
            CHECK(IsValidLayout(*result, sizes, padding));
        }
    }
}

TEST_CASE("The grid method puts every sprite in an equal cell")
{
    const std::vector<Size> sizes {{8, 8}, {4, 4}, {6, 2}, {8, 3}};
    const auto result {pixelpack::Pack(sizes, PackSettings {.padding = 1, .method = pixelpack::PlacingMethod::grid})};

    REQUIRE(result.has_value());

    for (const auto &placement : result->placements)
    {
        CHECK(placement.rect.x % 9 == 0);
        CHECK(placement.rect.y % 9 == 0);
    }
}

TEST_CASE("The basic method fills rows from left to right")
{
    const std::vector<Size> sizes {{4, 4}, {4, 4}, {4, 4}};
    const auto result {pixelpack::Pack(sizes, PackSettings {.maxW = 12, .maxH = 12, .fixedW = 12, .method = pixelpack::PlacingMethod::basic})};

    REQUIRE(result.has_value());
    CHECK(result->sheets[0].w == 12);
    CHECK(result->sheets[0].h == 4);
}

TEST_CASE("Rotation lets sprites fit that would not fit otherwise")
{
    const std::vector<Size> sizes {{2, 10}, {10, 2}};

    for (const auto &method : {pixelpack::PlacingMethod::basic, pixelpack::PlacingMethod::maxRects, pixelpack::PlacingMethod::polygon})
    {
        CAPTURE(pixelpack::GetPlacingMethodName(method));

        const auto plain {pixelpack::Pack(sizes, PackSettings {.maxW = 10, .maxH = 10, .method = method})};
        const auto rotated {pixelpack::Pack(sizes, PackSettings {.maxW = 10, .maxH = 10, .canRotate = true, .method = method})};

        CHECK_FALSE(plain.has_value());
        REQUIRE(rotated.has_value());
        CHECK(IsValidLayout(*rotated, sizes, 0));
        CHECK((rotated->placements[0].isRotated || rotated->placements[1].isRotated));
    }
}

TEST_CASE("Rotation accepts a sprite that only fits turned")
{
    const std::vector<Size> sizes {{20, 4}};

    CHECK_FALSE(pixelpack::Pack(sizes, PackSettings {.maxW = 8, .maxH = 32}).has_value());
    CHECK(pixelpack::Pack(sizes, PackSettings {.maxW = 8, .maxH = 32, .canRotate = true}).has_value());
}

TEST_CASE("Rotation leaves the upright sprites as they are")
{
    const std::vector<Size> sizes {{20, 4}, {4, 2}};
    const PackSettings settings {.maxW = 8, .maxH = 32, .canRotate = true};

    CHECK_FALSE(pixelpack::Pack(sizes, settings, {}, {true, false}).has_value());

    const auto result {pixelpack::Pack(sizes, settings, {}, {false, true})};

    REQUIRE(result.has_value());
    CHECK(result->placements[0].isRotated);
    CHECK_FALSE(result->placements[1].isRotated);
}

TEST_CASE("The polygon method nests sprites using their outline")
{
    const std::vector<Size> sizes {{8, 8}, {8, 8}};
    const std::vector<std::vector<pixelpack::Point>> hulls
    {
        {{.x = 0, .y = 0}, {.x = 8, .y = 0}, {.x = 8, .y = 8}},
        {{.x = 0, .y = 0}, {.x = 0, .y = 8}, {.x = 8, .y = 8}}
    };

    const auto polygon {pixelpack::Pack(sizes, PackSettings {.maxW = 8, .maxH = 16, .method = pixelpack::PlacingMethod::polygon}, hulls)};
    const auto rects {pixelpack::Pack(sizes, PackSettings {.maxW = 8, .maxH = 16})};

    REQUIRE(polygon.has_value());
    REQUIRE(rects.has_value());
    CHECK(rects->sheets[0].h == 16);
    CHECK(polygon->sheets[0].h < 16);
}

TEST_CASE("Pack reports an outline count that does not match the sprites")
{
    const std::vector<Size> sizes {{8, 8}, {8, 8}};
    const std::vector<std::vector<pixelpack::Point>> hulls {{{.x = 0, .y = 0}, {.x = 8, .y = 0}, {.x = 8, .y = 8}}};

    CHECK_FALSE(pixelpack::Pack(sizes, PackSettings {.method = pixelpack::PlacingMethod::polygon}, hulls).has_value());
}

TEST_CASE("Placing method names parse back to their values")
{
    for (const auto &option : pixelpack::kPlacingMethods)
    {
        CHECK(pixelpack::ParsePlacingMethod(option.name) == option.value);
    }

    CHECK_FALSE(pixelpack::ParsePlacingMethod("skyline").has_value());
}

TEST_CASE("Every pack mode produces a valid layout")
{
    const auto sizes {MakeManySizes()};

    for (const auto &mode : pixelpack::kPackModes)
    {
        CAPTURE(mode.name);

        const auto result {pixelpack::Pack(sizes, PackSettings {.maxW = 512, .maxH = 512, .padding = 1, .mode = mode.value})};

        REQUIRE(result.has_value());
        CHECK(IsValidLayout(*result, sizes, 1));
    }
}

TEST_CASE("Pack mode names parse back to their values")
{
    for (const auto &option : pixelpack::kPackModes)
    {
        CHECK(pixelpack::ParsePackMode(option.name) == option.value);
    }

    CHECK_FALSE(pixelpack::ParsePackMode("perfect").has_value());
}

TEST_CASE("Every heuristic produces a valid layout")
{
    const auto sizes {MakeManySizes()};

    for (const auto &heuristic : pixelpack::kHeuristics)
    {
        for (const auto &mode : pixelpack::kPackModes)
        {
            CAPTURE(heuristic.name);
            CAPTURE(mode.name);

            const auto result {pixelpack::Pack(sizes, PackSettings {.maxW = 512, .maxH = 512, .padding = 1, .mode = mode.value, .heuristic = heuristic.value})};

            REQUIRE(result.has_value());
            CHECK(IsValidLayout(*result, sizes, 1));
        }
    }
}

TEST_CASE("Heuristic names parse back to their values")
{
    for (const auto &option : pixelpack::kHeuristics)
    {
        CHECK(pixelpack::ParseHeuristic(option.name) == option.value);
    }

    CHECK_FALSE(pixelpack::ParseHeuristic("guess").has_value());
}
