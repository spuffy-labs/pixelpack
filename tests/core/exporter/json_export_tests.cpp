#include "core/exporter/json_export.hpp"
#include "support/test_helpers.hpp"
#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

namespace
{
    constexpr auto kJsonIndent {2};

    [[nodiscard]] nlohmann::json ExportTrimmed(const pixelpack::TrimMode trim)
    {
        pixelpack::Sprite sprite {pixelpack::test::MakeSprite("a", 4, 4, 1)};
        sprite.offset = {.x = 3, .y = 2};
        sprite.sourceW = 10;
        sprite.sourceH = 8;

        const std::vector<pixelpack::Sprite> sprites {sprite};
        const pixelpack::PackResult result {.sheets = {{.w = 8, .h = 8}}, .placements = {{.rect = {1, 1, 4, 4}}}};
        const std::vector<pixelpack::SpriteLink> links {{.master = 0}};

        return nlohmann::json::parse(pixelpack::ExportJson({.sprites = sprites, .links = links, .layout = result, .imageName = "a.png", .pixelFormat = "RGBA8888", .trim = trim}))["frames"][0];
    }

    [[nodiscard]] std::string ReadGolden(const std::string &name)
    {
        std::ifstream file(std::filesystem::path(PIXELPACK_TEST_GOLDEN_DIR) / name);
        return std::string(std::istreambuf_iterator<char>(file), {});
    }

    [[nodiscard]] std::string ExportWithFixedVersion(const pixelpack::JsonLayout layout)
    {
        const std::vector<pixelpack::Sprite> sprites
        {
            pixelpack::test::MakeSprite("red.png", 8, 8, 1),
            pixelpack::test::MakeSprite("blue.png", 4, 4, 2),
            pixelpack::test::MakeSprite("green.png", 4, 4, 3),
        };

        const pixelpack::PackResult result {.sheets = {{.w = 8, .h = 16}}, .placements = {{.rect = {0, 0, 8, 8}}, {.rect = {0, 8, 4, 4}}, {.rect = {4, 8, 4, 4}}}};
        const std::vector<pixelpack::SpriteLink> links {{.master = 0}, {.master = 1}, {.master = 2}};
        auto document = nlohmann::ordered_json::parse(pixelpack::ExportJson({.sprites = sprites, .links = links, .layout = result, .imageName = "atlas.png", .pixelFormat = "RGBA8888", .jsonLayout = layout}));
        document["meta"]["version"] = "test";
        return document.dump(kJsonIndent) + '\n';
    }
}

TEST_CASE("ExportJson matches the golden JSON array")
{
    CHECK(ExportWithFixedVersion(pixelpack::JsonLayout::array) == ReadGolden("array.json"));
}

TEST_CASE("ExportJson matches the golden JSON hash")
{
    CHECK(ExportWithFixedVersion(pixelpack::JsonLayout::hash) == ReadGolden("hash.json"));
}

TEST_CASE("ExportJson writes rotated frames, scale and the sheet size")
{
    const std::vector<pixelpack::Sprite> sprites {pixelpack::test::MakeSprite("a", 8, 4, 1)};
    const pixelpack::PackResult result {.sheets = {{.w = 4, .h = 8}}, .placements = {{.isRotated = true, .rect = {0, 0, 4, 8}}}};
    const std::vector<pixelpack::SpriteLink> links {{.master = 0}};
    const auto document = nlohmann::json::parse(pixelpack::ExportJson({.scalePercent = 50, .sprites = sprites, .links = links, .layout = result, .imageName = "a.png", .pixelFormat = "RGBA8888"}));

    CHECK(document["frames"][0]["rotated"] == true);
    CHECK(document["frames"][0]["frame"]["w"] == 4);
    CHECK(document["frames"][0]["frame"]["h"] == 8);
    CHECK(document["frames"][0]["sourceSize"]["w"] == 8);
    CHECK(document["frames"][0]["sourceSize"]["h"] == 4);
    CHECK(document["meta"]["size"]["w"] == 4);
    CHECK(document["meta"]["scale"] == "0.5");
    CHECK_FALSE(document["frames"][0].contains("stack"));
}

TEST_CASE("ExportJson describes stacked sprites with the master and a transform")
{
    const std::vector<pixelpack::Sprite> sprites {pixelpack::test::MakeSprite("a", 4, 2, 1), pixelpack::test::MakeSprite("b", 4, 2, 1), pixelpack::test::MakeSprite("c", 2, 4, 1), pixelpack::test::MakeSprite("d", 4, 2, 1)};
    const pixelpack::PackResult result
    {
        .sheets = {{.w = 4, .h = 2}},
        .placements = {{.rect = {0, 0, 4, 2}}, {.rect = {0, 0, 4, 2}}, {.rect = {0, 0, 4, 2}}, {.rect = {0, 0, 4, 2}}}
    };

    const std::vector<pixelpack::SpriteLink> links
    {
        {.master = 0},
        {.master = 0, .transform = {.turns = 0, .isFlipped = true}},
        {.master = 0, .transform = {.turns = 1, .isFlipped = false}},
        {.master = 0, .transform = {.turns = 2, .isFlipped = true}}
    };

    const auto document = nlohmann::json::parse(pixelpack::ExportJson({.sprites = sprites, .links = links, .layout = result, .imageName = "a.png", .pixelFormat = "RGBA8888"}));
    const auto &frames {document["frames"]};

    CHECK(frames[1]["stack"]["of"] == "a");
    CHECK(frames[1]["stack"]["flipX"] == true);
    CHECK(frames[1]["stack"]["flipY"] == false);
    CHECK(frames[1]["stack"]["rotation"] == 0);
    CHECK(frames[1]["frame"] == frames[0]["frame"]);
    CHECK(frames[2]["stack"]["rotation"] == 90);
    CHECK(frames[2]["sourceSize"]["w"] == 2);
    CHECK(frames[3]["stack"]["flipX"] == false);
    CHECK(frames[3]["stack"]["flipY"] == true);
    CHECK(frames[3]["stack"]["rotation"] == 0);
}

TEST_CASE("ExportJson writes a mesh for polygon sprites")
{
    std::vector<pixelpack::Sprite> sprites {pixelpack::test::MakeSprite("a", 4, 4, 1)};
    sprites[0].hull = {{.x = 0, .y = 0}, {.x = 4, .y = 0}, {.x = 4, .y = 4}, {.x = 0, .y = 4}};

    const pixelpack::PackResult result {.sheets = {{.w = 16, .h = 16}}, .placements = {{.rect = {8, 2, 4, 4}}}};
    const std::vector<pixelpack::SpriteLink> links {{.master = 0}};
    const auto document = nlohmann::json::parse(pixelpack::ExportJson({.sprites = sprites, .links = links, .layout = result, .imageName = "a.png", .pixelFormat = "RGBA8888"}));
    const auto &frame {document["frames"][0]};

    REQUIRE(frame["vertices"].size() == 4);
    CHECK(frame["vertices"][2] == nlohmann::json::array({4, 4}));
    CHECK(frame["verticesUV"][2] == nlohmann::json::array({12, 6}));
    CHECK(frame["triangles"] == nlohmann::json::array({nlohmann::json::array({0, 1, 2}), nlohmann::json::array({0, 2, 3})}));
}

TEST_CASE("ExportJson only lists the sprites of the requested sheet")
{
    const std::vector<pixelpack::Sprite> sprites {pixelpack::test::MakeSprite("a", 4, 4, 1), pixelpack::test::MakeSprite("b", 4, 4, 2)};
    const pixelpack::PackResult result {.sheets = {{.w = 4, .h = 4}, {.w = 4, .h = 4}}, .placements = {{.sheet = 0, .rect = {0, 0, 4, 4}}, {.sheet = 1, .rect = {0, 0, 4, 4}}}};
    const std::vector<pixelpack::SpriteLink> links {{.master = 0}, {.master = 1}};
    const auto document = nlohmann::json::parse(pixelpack::ExportJson({.sheet = 1, .sprites = sprites, .links = links, .layout = result, .imageName = "a-1.png", .pixelFormat = "RGBA8888"}));

    REQUIRE(document["frames"].size() == 1);
    CHECK(document["frames"][0]["filename"] == "b");
}

TEST_CASE("ExportJson without trimming describes the stored size")
{
    const auto frame = ExportTrimmed(pixelpack::TrimMode::none);

    CHECK(frame["trimmed"] == false);
    CHECK(frame["sourceSize"]["w"] == 4);
    CHECK(frame["spriteSourceSize"]["x"] == 0);
}

TEST_CASE("ExportJson with Trim keeps the original size and the offset")
{
    for (const auto mode : {pixelpack::TrimMode::trim, pixelpack::TrimMode::polygon})
    {
        const auto frame = ExportTrimmed(mode);

        CHECK(frame["trimmed"] == true);
        CHECK(frame["sourceSize"]["w"] == 10);
        CHECK(frame["sourceSize"]["h"] == 8);
        CHECK(frame["spriteSourceSize"]["x"] == 3);
        CHECK(frame["spriteSourceSize"]["y"] == 2);
        CHECK(frame["spriteSourceSize"]["w"] == 4);
    }
}

TEST_CASE("ExportJson with Trim (keep position) keeps the offset but not the original size")
{
    const auto frame = ExportTrimmed(pixelpack::TrimMode::keepPosition);

    CHECK(frame["trimmed"] == true);
    CHECK(frame["sourceSize"]["w"] == 4);
    CHECK(frame["spriteSourceSize"]["x"] == 3);
    CHECK(frame["spriteSourceSize"]["y"] == 2);
}

TEST_CASE("ExportJson with Trim (flush position) forgets the original size and the offset")
{
    const auto frame = ExportTrimmed(pixelpack::TrimMode::flushPosition);

    CHECK(frame["trimmed"] == false);
    CHECK(frame["sourceSize"]["w"] == 4);
    CHECK(frame["spriteSourceSize"]["x"] == 0);
    CHECK(frame["spriteSourceSize"]["y"] == 0);
}

TEST_CASE("ExportJson places the vertices of a trimmed polygon in the original sprite")
{
    pixelpack::Sprite sprite {pixelpack::test::MakeSprite("a", 4, 4, 1)};
    sprite.hull = {{.x = 0, .y = 0}, {.x = 4, .y = 0}, {.x = 4, .y = 4}, {.x = 0, .y = 4}};
    sprite.offset = {.x = 3, .y = 2};
    sprite.sourceW = 10;
    sprite.sourceH = 8;

    const std::vector<pixelpack::Sprite> sprites {sprite};
    const pixelpack::PackResult result {.sheets = {{.w = 8, .h = 8}}, .placements = {{.rect = {1, 1, 4, 4}}}};
    const std::vector<pixelpack::SpriteLink> links {{.master = 0}};
    const auto document = nlohmann::json::parse(pixelpack::ExportJson({.sprites = sprites, .links = links, .layout = result, .imageName = "a.png", .pixelFormat = "RGBA8888", .trim = pixelpack::TrimMode::polygon}));
    const auto &frame {document["frames"][0]};

    CHECK(frame["vertices"][0] == nlohmann::json::array({3, 2}));
    CHECK(frame["verticesUV"][0] == nlohmann::json::array({1, 1}));
}

TEST_CASE("ExportJson in strict mode keeps only the TexturePacker fields and the Phaser 9-slice borders")
{
    auto button {pixelpack::test::MakeSprite("button.png", 10, 6, 1)};
    button.scale = 0.5;
    button.slice = pixelpack::NineSlice {.middleW = 2, .borders = {.left = 3, .top = 2, .right = 4, .bottom = 1}};
    const std::vector<pixelpack::Sprite> sprites {button, pixelpack::test::MakeSprite("copy.png", 10, 6, 1)};
    const pixelpack::PackResult result {.sheets = {{.w = 10, .h = 6}}, .placements = {{.rect = {0, 0, 10, 6}}, {.rect = {0, 0, 10, 6}}}};
    const std::vector<pixelpack::SpriteLink> links {{.master = 0}, {.master = 0}};
    const auto document = nlohmann::json::parse(pixelpack::ExportJson({.isStrict = true, .sprites = sprites, .links = links, .layout = result, .imageName = "atlas.png", .jsonLayout = pixelpack::JsonLayout::hash}));
    const auto &frame {document["frames"]["button.png"]};

    CHECK(frame["scale9Borders"] == nlohmann::json {{"x", 3}, {"y", 2}, {"w", 3}, {"h", 3}});
    CHECK_FALSE(frame.contains("nineSlice"));
    CHECK_FALSE(frame.contains("scale"));
    CHECK_FALSE(document["frames"]["copy.png"].contains("stack"));
    CHECK(document["frames"]["copy.png"]["frame"] == frame["frame"]);
}
