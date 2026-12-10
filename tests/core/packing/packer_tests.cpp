#include "support/layout_checks.hpp"
#include <doctest/doctest.h>

namespace
{
    using pixelpack::PackSettings;

    using pixelpack::Rect;

    using pixelpack::Size;

    using pixelpack::test::CollectRects;

    using pixelpack::test::IsValidLayout;

    using pixelpack::test::MakeManySizes;
}

TEST_CASE("Pack produces the expected layout for a known case")
{
    const std::vector<Size> sizes {{8, 8}, {4, 4}, {4, 4}};
    const auto result {pixelpack::Pack(sizes, PackSettings {.constraint = pixelpack::SizeConstraint::powerOfTwo})};

    REQUIRE(result.has_value());
    CHECK(result->sheets[0].w == 8);
    CHECK(result->sheets[0].h == 16);
    CHECK(CollectRects(*result) == std::vector<Rect> {{0, 0, 8, 8}, {0, 8, 4, 4}, {4, 8, 4, 4}});
}

TEST_CASE("Pack never overlaps sprites and stays inside the atlas")
{
    const auto sizes {MakeManySizes()};

    for (const auto padding : {0, 1, 3})
    {
        const auto result {pixelpack::Pack(sizes, PackSettings {.maxW = 512, .maxH = 512, .padding = padding})};

        REQUIRE(result.has_value());
        CHECK(result->sheets[0].w <= 512);
        CHECK(result->sheets[0].h <= 512);
        CHECK(IsValidLayout(*result, sizes, padding));
    }
}

TEST_CASE("Pack is deterministic")
{
    const auto sizes {MakeManySizes()};
    const PackSettings settings {.maxW = 512, .maxH = 512, .padding = 2, .canRotate = true, .mode = pixelpack::PackMode::best};
    const auto first = pixelpack::Pack(sizes, settings);
    const auto second = pixelpack::Pack(sizes, settings);

    REQUIRE(first.has_value());
    REQUIRE(second.has_value());
    CHECK(CollectRects(*first) == CollectRects(*second));
    REQUIRE(first->sheets.size() == second->sheets.size());

    for (std::size_t idx {0}; idx < first->sheets.size(); ++idx)
    {
        CHECK(first->sheets[idx].w == second->sheets[idx].w);
        CHECK(first->sheets[idx].h == second->sheets[idx].h);
    }

    for (std::size_t idx {0}; idx < first->placements.size(); ++idx)
    {
        CHECK(first->placements[idx].isRotated == second->placements[idx].isRotated);
        CHECK(first->placements[idx].sheet == second->placements[idx].sheet);
    }
}

TEST_CASE("Pack fits a sprite that is exactly the maximum size")
{
    const std::vector<Size> sizes {{64, 64}};
    const auto result {pixelpack::Pack(sizes, PackSettings {.maxW = 64, .maxH = 64, .padding = 0})};

    REQUIRE(result.has_value());
    CHECK(result->sheets[0].w == 64);
    CHECK(result->sheets[0].h == 64);
}

TEST_CASE("Pack keeps the requested padding between sprites")
{
    const std::vector<Size> sizes {{4, 4}, {4, 4}};
    const auto result {pixelpack::Pack(sizes, PackSettings {.maxW = 16, .maxH = 16, .padding = 2})};

    REQUIRE(result.has_value());
    CHECK(IsValidLayout(*result, sizes, 2));
}

TEST_CASE("Pack reports invalid input")
{
    CHECK_FALSE(pixelpack::Pack(std::vector<Size> {}, PackSettings {}).has_value());
    CHECK_FALSE(pixelpack::Pack(std::vector<Size> {{0, 4}}, PackSettings {}).has_value());
    CHECK_FALSE(pixelpack::Pack(std::vector<Size> {{4, 4}}, PackSettings {.maxW = 0, .maxH = 0, .padding = 0}).has_value());
    CHECK_FALSE(pixelpack::Pack(std::vector<Size> {{4, 4}}, PackSettings {.maxW = 8, .maxH = 8, .padding = -1}).has_value());
    CHECK_FALSE(pixelpack::Pack(std::vector<Size> {{9, 4}}, PackSettings {.maxW = 8, .maxH = 8, .padding = 0}).has_value());
}

TEST_CASE("Pack reports sprites that do not fit together")
{
    const std::vector<Size> sizes {{8, 8}, {8, 8}};

    CHECK_FALSE(pixelpack::Pack(sizes, PackSettings {.maxW = 8, .maxH = 8, .padding = 0}).has_value());
}

TEST_CASE("Multipack spreads the sprites over as many sheets as needed")
{
    const std::vector<Size> sizes {{8, 8}, {8, 8}, {8, 8}, {8, 8}, {8, 8}};
    const PackSettings single {.maxW = 8, .maxH = 8};
    const PackSettings multi {.maxW = 8, .maxH = 8, .canMultipack = true};

    CHECK_FALSE(pixelpack::Pack(sizes, single).has_value());

    const auto result {pixelpack::Pack(sizes, multi)};

    REQUIRE(result.has_value());
    CHECK(result->sheets.size() == 5);
    CHECK(IsValidLayout(*result, sizes, 0));
}

TEST_CASE("Multipack shrinks the last sheet")
{
    const std::vector<Size> sizes {{8, 8}, {8, 8}, {8, 8}};
    const auto result {pixelpack::Pack(sizes, PackSettings {.maxW = 16, .maxH = 8, .canMultipack = true})};

    REQUIRE(result.has_value());
    REQUIRE(result->sheets.size() == 2);
    CHECK(result->sheets[0].w == 16);
    CHECK(result->sheets[1].w == 8);
    CHECK(result->placements[2].sheet == 1);
    CHECK(IsValidLayout(*result, sizes, 0));
}

TEST_CASE("Multipack with a single sheet still reports one sheet")
{
    const std::vector<Size> sizes {{4, 4}, {4, 4}};
    const auto result {pixelpack::Pack(sizes, PackSettings {.canMultipack = true})};

    REQUIRE(result.has_value());
    CHECK(result->sheets.size() == 1);
}

TEST_CASE("A requested stop cancels the packing")
{
    std::stop_source source {};

    source.request_stop();

    const auto result {pixelpack::Pack(MakeManySizes(), PackSettings {.mode = pixelpack::PackMode::best}, {}, {}, source.get_token())};

    REQUIRE_FALSE(result.has_value());
    CHECK(result.error() == pixelpack::kCancelled);
}
