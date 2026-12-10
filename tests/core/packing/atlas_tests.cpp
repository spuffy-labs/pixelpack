#include "core/packing/atlas.hpp"
#include "support/test_helpers.hpp"
#include <doctest/doctest.h>

namespace
{
    [[nodiscard]] std::vector<pixelpack::SpriteLink> MakeOwnLinks(const std::size_t count)
    {
        std::vector<pixelpack::SpriteLink> links(count);

        for (std::size_t idx {0}; idx < count; ++idx)
        {
            links[idx].master = idx;
        }

        return links;
    }
}

TEST_CASE("ComposeAtlas copies each sprite to its placement")
{
    const std::vector<pixelpack::Sprite> sprites
    {
        pixelpack::test::MakeSprite("a", 2, 2, 10),
        pixelpack::test::MakeSprite("b", 1, 1, 20),
    };

    const pixelpack::PackResult result {.sheets = {{.w = 4, .h = 4}}, .placements = {{.rect = {0, 0, 2, 2}}, {.rect = {3, 3, 1, 1}}}};
    const auto atlases {pixelpack::ComposeAtlas(sprites, MakeOwnLinks(2), result)};

    REQUIRE(atlases.has_value());
    REQUIRE(atlases->size() == 1);

    const auto &atlas {(*atlases)[0]};

    CHECK(atlas.w == 4);
    CHECK(atlas.h == 4);
    CHECK(atlas.pixels[pixelpack::ComputePixelOffset(4, 0, 0)] == 10);
    CHECK(atlas.pixels[pixelpack::ComputePixelOffset(4, 1, 1)] == 10);
    CHECK(atlas.pixels[pixelpack::ComputePixelOffset(4, 3, 3)] == 20);
    CHECK(atlas.pixels[pixelpack::ComputePixelOffset(4, 2, 2)] == 0);
    CHECK(atlas.pixels[pixelpack::ComputePixelOffset(4, 3, 0)] == 0);
}

TEST_CASE("ComposeAtlas stores a rotated sprite turned clockwise")
{
    pixelpack::Sprite sprite {.name = "a", .image = {.w = 2, .h = 1, .pixels = {1, 1, 1, 255, 2, 2, 2, 255}}};
    const pixelpack::PackResult result {.sheets = {{.w = 1, .h = 2}}, .placements = {{.isRotated = true, .rect = {0, 0, 1, 2}}}};
    const std::vector<pixelpack::Sprite> sprites {sprite};
    const auto atlases {pixelpack::ComposeAtlas(sprites, MakeOwnLinks(1), result)};

    REQUIRE(atlases.has_value());
    CHECK((*atlases)[0].pixels[pixelpack::ComputePixelOffset(1, 0, 0)] == 1);
    CHECK((*atlases)[0].pixels[pixelpack::ComputePixelOffset(1, 0, 1)] == 2);
}

TEST_CASE("ComposeAtlas stores a rotated sprite turned counter-clockwise for libGDX")
{
    pixelpack::Sprite sprite {.name = "a", .image = {.w = 2, .h = 1, .pixels = {1, 1, 1, 255, 2, 2, 2, 255}}};
    const pixelpack::PackResult result {.sheets = {{.w = 1, .h = 2}}, .placements = {{.isRotated = true, .rect = {0, 0, 1, 2}}}};
    const std::vector<pixelpack::Sprite> sprites {sprite};
    const auto atlases {pixelpack::ComposeAtlas(sprites, MakeOwnLinks(1), result, {.rotationTurns = 3})};

    REQUIRE(atlases.has_value());
    CHECK((*atlases)[0].pixels[pixelpack::ComputePixelOffset(1, 0, 0)] == 2);
    CHECK((*atlases)[0].pixels[pixelpack::ComputePixelOffset(1, 0, 1)] == 1);
}

TEST_CASE("ComposeAtlas writes several sheets and skips stacked sprites")
{
    const std::vector<pixelpack::Sprite> sprites {pixelpack::test::MakeSprite("a", 2, 2, 10), pixelpack::test::MakeSprite("b", 2, 2, 10), pixelpack::test::MakeSprite("c", 2, 2, 30)};
    auto links {MakeOwnLinks(3)};
    links[1].master = 0;

    const pixelpack::PackResult result {.sheets = {{.w = 2, .h = 2}, {.w = 2, .h = 2}}, .placements = {{.sheet = 0, .rect = {0, 0, 2, 2}}, {.sheet = 0, .rect = {0, 0, 2, 2}}, {.sheet = 1, .rect = {0, 0, 2, 2}}}};
    const auto atlases {pixelpack::ComposeAtlas(sprites, links, result)};

    REQUIRE(atlases.has_value());
    REQUIRE(atlases->size() == 2);
    CHECK((*atlases)[0].pixels[0] == 10);
    CHECK((*atlases)[1].pixels[0] == 30);
}

TEST_CASE("ComposeAtlas copies only the pixels inside the outline of a polygon sprite")
{
    pixelpack::Sprite sprite {pixelpack::test::MakeSprite("a", 4, 4, 9)};
    sprite.hull = {{.x = 0, .y = 0}, {.x = 4, .y = 4}, {.x = 0, .y = 4}};

    const std::vector<pixelpack::Sprite> sprites {sprite};
    const pixelpack::PackResult result {.sheets = {{.w = 4, .h = 4}}, .placements = {{.rect = {0, 0, 4, 4}}}};
    const auto atlases {pixelpack::ComposeAtlas(sprites, MakeOwnLinks(1), result, {.isMasked = true})};

    REQUIRE(atlases.has_value());
    CHECK((*atlases)[0].pixels[pixelpack::ComputePixelOffset(4, 0, 3)] == 9);
    CHECK((*atlases)[0].pixels[pixelpack::ComputePixelOffset(4, 3, 0)] == 0);
}

TEST_CASE("ComposeAtlas reports mismatched input")
{
    const std::vector<pixelpack::Sprite> sprites {pixelpack::test::MakeSprite("a", 2, 2, 10)};
    const pixelpack::PackResult wrongCount {.sheets = {{.w = 4, .h = 4}}, .placements = {}};
    const pixelpack::PackResult wrongSize {.sheets = {{.w = 4, .h = 4}}, .placements = {{.rect = {0, 0, 3, 3}}}};
    const pixelpack::PackResult wrongSheet {.sheets = {{.w = 4, .h = 4}}, .placements = {{.sheet = 3, .rect = {0, 0, 2, 2}}}};

    CHECK_FALSE(pixelpack::ComposeAtlas(sprites, MakeOwnLinks(1), wrongCount).has_value());
    CHECK_FALSE(pixelpack::ComposeAtlas(sprites, MakeOwnLinks(1), wrongSize).has_value());
    CHECK_FALSE(pixelpack::ComposeAtlas(sprites, MakeOwnLinks(1), wrongSheet).has_value());
}

TEST_CASE("ComposeAtlas ignores the outline of a sprite unless masking is requested")
{
    pixelpack::Sprite sprite {pixelpack::test::MakeSprite("a", 4, 4, 9)};
    sprite.hull = {{.x = 0, .y = 0}, {.x = 4, .y = 4}, {.x = 0, .y = 4}};

    const std::vector<pixelpack::Sprite> sprites {sprite};
    const pixelpack::PackResult result {.sheets = {{.w = 4, .h = 4}}, .placements = {{.rect = {0, 0, 4, 4}}}};
    const auto atlases {pixelpack::ComposeAtlas(sprites, MakeOwnLinks(1), result)};

    REQUIRE(atlases.has_value());
    CHECK((*atlases)[0].pixels[pixelpack::ComputePixelOffset(4, 3, 0)] == 9);
}

TEST_CASE("ComposeAtlas extrudes the edge pixels of a sprite")
{
    pixelpack::Image image {.w = 2, .h = 2, .pixels = {1, 0, 0, 255, 2, 0, 0, 255, 3, 0, 0, 255, 4, 0, 0, 255}};
    const std::vector<pixelpack::Sprite> sprites {{.name = "a", .image = image}};
    const pixelpack::PackResult result {.sheets = {{.w = 6, .h = 6}}, .placements = {{.rect = {2, 2, 2, 2}}}};
    const auto atlases {pixelpack::ComposeAtlas(sprites, MakeOwnLinks(1), result, {.extrude = 2})};

    REQUIRE(atlases.has_value());

    const auto &atlas {(*atlases)[0]};

    CHECK(atlas.pixels[pixelpack::ComputePixelOffset(6, 0, 0)] == 1);
    CHECK(atlas.pixels[pixelpack::ComputePixelOffset(6, 1, 3)] == 3);
    CHECK(atlas.pixels[pixelpack::ComputePixelOffset(6, 5, 0)] == 2);
    CHECK(atlas.pixels[pixelpack::ComputePixelOffset(6, 0, 5)] == 3);
    CHECK(atlas.pixels[pixelpack::ComputePixelOffset(6, 5, 5)] == 4);
    CHECK(atlas.pixels[pixelpack::ComputePixelOffset(6, 2, 2)] == 1);
    CHECK(atlas.pixels[pixelpack::ComputePixelOffset(6, 3, 3)] == 4);
}

TEST_CASE("ComposeAtlas extrudes a rotated sprite around its stored image")
{
    pixelpack::Image image {.w = 2, .h = 1, .pixels = {1, 0, 0, 255, 2, 0, 0, 255}};
    const std::vector<pixelpack::Sprite> sprites {{.name = "a", .image = image}};
    const pixelpack::PackResult result {.sheets = {{.w = 3, .h = 4}}, .placements = {{.isRotated = true, .rect = {1, 1, 1, 2}}}};
    const auto atlases {pixelpack::ComposeAtlas(sprites, MakeOwnLinks(1), result, {.extrude = 1})};

    REQUIRE(atlases.has_value());
    CHECK((*atlases)[0].pixels[pixelpack::ComputePixelOffset(3, 0, 0)] == 1);
    CHECK((*atlases)[0].pixels[pixelpack::ComputePixelOffset(3, 2, 3)] == 2);
}

TEST_CASE("ComposeAtlas reports an extrusion that leaves the sheet")
{
    const std::vector<pixelpack::Sprite> sprites {pixelpack::test::MakeSprite("a", 2, 2, 10)};
    const pixelpack::PackResult result {.sheets = {{.w = 2, .h = 2}}, .placements = {{.rect = {0, 0, 2, 2}}}};

    CHECK_FALSE(pixelpack::ComposeAtlas(sprites, MakeOwnLinks(1), result, {.extrude = 1}).has_value());
}
