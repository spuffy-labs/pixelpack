#include "core/packing/stacking.hpp"
#include <doctest/doctest.h>

namespace
{
    [[nodiscard]] pixelpack::Image MakePatternImage(const int w, const int h)
    {
        pixelpack::Image image {.w = w, .h = h, .pixels = std::vector<std::uint8_t>(pixelpack::ComputePixelOffset(w, 0, h), 0)};

        for (int idx {0}; idx < w * h; ++idx)
        {
            const auto offset {static_cast<std::size_t>(idx) * 4};

            image.pixels[offset] = static_cast<std::uint8_t>(idx * 7 + 1);
            image.pixels[offset + pixelpack::kAlphaChannel] = 255;
        }

        return image;
    }

    [[nodiscard]] pixelpack::Sprite MakeNamedSprite(const char *const name, pixelpack::Image image)
    {
        return {.name = name, .image = std::move(image)};
    }
}

TEST_CASE("FindStacks without any flag leaves every sprite alone")
{
    const std::vector<pixelpack::Sprite> sprites {MakeNamedSprite("a", MakePatternImage(3, 2)), MakeNamedSprite("b", MakePatternImage(3, 2))};
    const auto links {pixelpack::FindStacks(sprites, {})};

    CHECK(links[0].master == 0);
    CHECK(links[1].master == 1);
}

TEST_CASE("FindStacks stacks identical sprites on the first one")
{
    const std::vector<pixelpack::Sprite> sprites {MakeNamedSprite("a", MakePatternImage(3, 2)), MakeNamedSprite("b", MakePatternImage(4, 4)), MakeNamedSprite("c", MakePatternImage(3, 2))};
    const auto links {pixelpack::FindStacks(sprites, {.shouldStackIdentical = true})};

    CHECK(links[0].master == 0);
    CHECK(links[1].master == 1);
    CHECK(links[2].master == 0);
    CHECK(links[2].transform == pixelpack::Transform {});
}

TEST_CASE("FindStacks treats transparent pixels as equal whatever their color")
{
    auto first {MakePatternImage(2, 2)};
    auto second {MakePatternImage(2, 2)};
    first.pixels[3] = 0;
    second.pixels[3] = 0;
    second.pixels[0] = 99;

    const std::vector<pixelpack::Sprite> sprites {MakeNamedSprite("a", first), MakeNamedSprite("b", second)};

    CHECK(pixelpack::FindStacks(sprites, {.shouldStackIdentical = true})[1].master == 0);
}

TEST_CASE("FindStacks finds flipped copies only when asked to")
{
    const auto image {MakePatternImage(3, 2)};
    const std::vector<pixelpack::Sprite> sprites
    {
        MakeNamedSprite("a", image),
        MakeNamedSprite("b", pixelpack::ApplyTransform(image, {.turns = 0, .isFlipped = true})),
        MakeNamedSprite("c", pixelpack::ApplyTransform(image, {.turns = 2, .isFlipped = true})),
        MakeNamedSprite("d", pixelpack::ApplyTransform(image, {.turns = 1, .isFlipped = false}))
    };

    const auto flipped {pixelpack::FindStacks(sprites, {.shouldStackFlipped = true})};

    CHECK(flipped[1].master == 0);
    CHECK(flipped[1].transform == pixelpack::Transform {.turns = 0, .isFlipped = true});
    CHECK(flipped[2].master == 0);
    CHECK(flipped[2].transform == pixelpack::Transform {.turns = 2, .isFlipped = true});
    CHECK(flipped[3].master == 3);
    CHECK(pixelpack::FindStacks(sprites, {.shouldStackIdentical = true})[1].master == 1);
}

TEST_CASE("FindStacks finds rotated copies only when asked to")
{
    const auto image {MakePatternImage(3, 2)};
    const std::vector<pixelpack::Sprite> sprites
    {
        MakeNamedSprite("a", image),
        MakeNamedSprite("b", pixelpack::ApplyTransform(image, {.turns = 1, .isFlipped = false})),
        MakeNamedSprite("c", pixelpack::ApplyTransform(image, {.turns = 3, .isFlipped = false})),
        MakeNamedSprite("d", pixelpack::ApplyTransform(image, {.turns = 2, .isFlipped = false})),
        MakeNamedSprite("e", pixelpack::ApplyTransform(image, {.turns = 0, .isFlipped = true}))
    };

    const auto rotated {pixelpack::FindStacks(sprites, {.shouldStackRotated = true})};

    CHECK(rotated[1].master == 0);
    CHECK(rotated[1].transform == pixelpack::Transform {.turns = 1, .isFlipped = false});
    CHECK(rotated[2].master == 0);
    CHECK(rotated[3].master == 0);
    CHECK(rotated[4].master == 4);
}

TEST_CASE("FindStacks combines flips and turns when both are enabled")
{
    const auto image {MakePatternImage(3, 2)};
    const std::vector<pixelpack::Sprite> sprites {MakeNamedSprite("a", image), MakeNamedSprite("b", pixelpack::ApplyTransform(image, {.turns = 1, .isFlipped = true}))};
    const auto links {pixelpack::FindStacks(sprites, {.shouldStackFlipped = true, .shouldStackRotated = true})};

    CHECK(links[1].master == 0);
    CHECK(links[1].transform == pixelpack::Transform {.turns = 1, .isFlipped = true});
    CHECK(pixelpack::FindStacks(sprites, {.shouldStackFlipped = true})[1].master == 1);
    CHECK(pixelpack::FindStacks(sprites, {.shouldStackRotated = true})[1].master == 1);
}

TEST_CASE("Every link rebuilds its sprite from the master")
{
    const auto image {MakePatternImage(4, 3)};
    std::vector<pixelpack::Sprite> sprites {MakeNamedSprite("m", image)};

    for (const auto &transform : pixelpack::kTransforms)
    {
        sprites.push_back(MakeNamedSprite("t", pixelpack::ApplyTransform(image, transform)));
    }

    const auto links {pixelpack::FindStacks(sprites, {.shouldStackIdentical = true, .shouldStackFlipped = true, .shouldStackRotated = true})};

    for (std::size_t idx {1}; idx < sprites.size(); ++idx)
    {
        REQUIRE(links[idx].master == 0);
        CHECK(pixelpack::ApplyTransform(sprites[0].image, links[idx].transform).pixels == sprites[idx].image.pixels);
    }
}
