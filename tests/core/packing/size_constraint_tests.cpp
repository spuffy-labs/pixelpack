#include "support/layout_checks.hpp"
#include <doctest/doctest.h>
#include <algorithm>
#include <bit>

namespace
{
    using pixelpack::PackSettings;

    using pixelpack::Size;

    using pixelpack::test::IsValidLayout;

    using pixelpack::test::MakeManySizes;
}

TEST_CASE("Pack with any size finds the tightest atlas")
{
    const std::vector<Size> sizes {{8, 8}, {4, 4}, {4, 4}};
    const auto result {pixelpack::Pack(sizes, PackSettings {})};

    REQUIRE(result.has_value());
    CHECK(result->sheets[0].w == 8);
    CHECK(result->sheets[0].h == 12);
    CHECK(IsValidLayout(*result, sizes, 0));
}

TEST_CASE("Pack with multiple of 4 only chooses sides divisible by 4")
{
    const std::vector<Size> sizes {{10, 10}, {5, 5}, {5, 5}};
    const auto result {pixelpack::Pack(sizes, PackSettings {.constraint = pixelpack::SizeConstraint::multipleOf4})};

    REQUIRE(result.has_value());
    CHECK(result->sheets[0].w % 4 == 0);
    CHECK(result->sheets[0].h % 4 == 0);
    CHECK(IsValidLayout(*result, sizes, 0));
}

TEST_CASE("Pack with power of two only chooses power of two sides")
{
    const auto sizes {MakeManySizes()};
    const auto result {pixelpack::Pack(sizes, PackSettings {.maxW = 512, .maxH = 512, .constraint = pixelpack::SizeConstraint::powerOfTwo})};

    REQUIRE(result.has_value());
    CHECK(std::has_single_bit(static_cast<unsigned>(result->sheets[0].w)));
    CHECK(std::has_single_bit(static_cast<unsigned>(result->sheets[0].h)));
    CHECK(IsValidLayout(*result, sizes, 0));
}

TEST_CASE("Pack respects different maximum width and height")
{
    const auto sizes {MakeManySizes()};
    const auto result {pixelpack::Pack(sizes, PackSettings {.maxW = 1024, .maxH = 64})};

    REQUIRE(result.has_value());
    CHECK(result->sheets[0].w <= 1024);
    CHECK(result->sheets[0].h <= 64);
    CHECK(IsValidLayout(*result, sizes, 0));
}

TEST_CASE("Pack uses the fixed size and lets the packer choose the free side")
{
    const std::vector<Size> sizes {{8, 8}, {4, 4}, {4, 4}};
    const auto both {pixelpack::Pack(sizes, PackSettings {.fixedW = 32, .fixedH = 20})};
    const auto widthOnly {pixelpack::Pack(sizes, PackSettings {.fixedW = 16})};

    REQUIRE(both.has_value());
    CHECK(both->sheets[0].w == 32);
    CHECK(both->sheets[0].h == 20);
    REQUIRE(widthOnly.has_value());
    CHECK(widthOnly->sheets[0].w == 16);
    CHECK(widthOnly->sheets[0].h == 8);
    CHECK(IsValidLayout(*widthOnly, sizes, 0));
    CHECK_FALSE(pixelpack::Pack(sizes, PackSettings {.fixedW = 8, .fixedH = 8}).has_value());
}

TEST_CASE("Pack can force a square atlas")
{
    const std::vector<Size> sizes {{20, 4}, {20, 4}, {20, 4}};

    for (const auto constraint : {pixelpack::SizeConstraint::any, pixelpack::SizeConstraint::multipleOf4, pixelpack::SizeConstraint::powerOfTwo})
    {
        const auto result {pixelpack::Pack(sizes, PackSettings {.shouldForceSquare = true, .constraint = constraint})};

        REQUIRE(result.has_value());
        CHECK(result->sheets[0].w == result->sheets[0].h);
        CHECK(IsValidLayout(*result, sizes, 0));
    }

    const auto fixed {pixelpack::Pack(sizes, PackSettings {.fixedW = 24, .shouldForceSquare = true})};

    REQUIRE(fixed.has_value());
    CHECK(fixed->sheets[0].w == 24);
    CHECK(fixed->sheets[0].h == 24);
    CHECK_FALSE(pixelpack::Pack(sizes, PackSettings {.fixedW = 24, .fixedH = 32, .shouldForceSquare = true}).has_value());
}

TEST_CASE("Pack reports invalid size settings")
{
    const std::vector<Size> sizes {{4, 4}};

    CHECK_FALSE(pixelpack::Pack(sizes, PackSettings {.fixedW = -1}).has_value());
    CHECK_FALSE(pixelpack::Pack(sizes, PackSettings {.maxH = 0}).has_value());
    CHECK_FALSE(pixelpack::Pack(sizes, PackSettings {.fixedH = 2}).has_value());
}

TEST_CASE("Border padding keeps the sprites away from the edge of the atlas")
{
    const auto sizes {MakeManySizes()};

    for (const auto &method : pixelpack::kPlacingMethods)
    {
        CAPTURE(method.name);

        const auto result {pixelpack::Pack(sizes, PackSettings {.maxW = 512, .maxH = 512, .borderPadding = 5, .method = method.value})};

        REQUIRE(result.has_value());
        CHECK(IsValidLayout(*result, sizes, 0));

        for (const auto &placement : result->placements)
        {
            const auto &sheet {result->sheets[placement.sheet]};

            CHECK(placement.rect.x >= 5);
            CHECK(placement.rect.y >= 5);
            CHECK(placement.rect.x + placement.rect.w <= sheet.w - 5);
            CHECK(placement.rect.y + placement.rect.h <= sheet.h - 5);
        }
    }
}

TEST_CASE("Border padding counts against the maximum size")
{
    const std::vector<Size> sizes {{8, 8}};

    CHECK_FALSE(pixelpack::Pack(sizes, PackSettings {.maxW = 8, .maxH = 8, .borderPadding = 1}).has_value());
    CHECK(pixelpack::Pack(sizes, PackSettings {.maxW = 10, .maxH = 10, .borderPadding = 1}).has_value());
    CHECK_FALSE(pixelpack::Pack(sizes, PackSettings {.maxW = 10, .maxH = 10, .borderPadding = 5}).has_value());
    CHECK_FALSE(pixelpack::Pack(sizes, PackSettings {.borderPadding = -1}).has_value());
}

TEST_CASE("Border padding works with a fixed size, constraints and multipack")
{
    const std::vector<Size> sizes {{8, 8}, {8, 8}, {8, 8}};
    const auto fixed {pixelpack::Pack(sizes, PackSettings {.fixedW = 20, .fixedH = 20, .borderPadding = 2})};
    const auto pow2 {pixelpack::Pack(sizes, PackSettings {.borderPadding = 2, .constraint = pixelpack::SizeConstraint::powerOfTwo})};
    const auto multi {pixelpack::Pack(sizes, PackSettings {.maxW = 12, .maxH = 12, .borderPadding = 2, .canMultipack = true})};

    REQUIRE(fixed.has_value());
    CHECK(fixed->sheets[0].w == 20);
    CHECK(IsValidLayout(*fixed, sizes, 0));
    REQUIRE(pow2.has_value());
    CHECK(std::has_single_bit(static_cast<unsigned>(pow2->sheets[0].w)));
    REQUIRE(multi.has_value());
    CHECK(multi->sheets.size() == 3);
    CHECK(IsValidLayout(*multi, sizes, 0));
}

TEST_CASE("Pack prefers the squarer atlas when the area is almost the same")
{
    const auto sizes {MakeManySizes()};

    for (const auto mode : {pixelpack::PackMode::good, pixelpack::PackMode::best})
    {
        const auto result {pixelpack::Pack(sizes, PackSettings {.maxW = 4096, .maxH = 4096, .mode = mode})};

        REQUIRE(result.has_value());
        CAPTURE(result->sheets[0].w);
        CAPTURE(result->sheets[0].h);
        CHECK(std::max(result->sheets[0].w, result->sheets[0].h) <= 2 * std::min(result->sheets[0].w, result->sheets[0].h));
        CHECK(IsValidLayout(*result, sizes, 0));
    }
}
