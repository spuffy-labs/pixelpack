#include "core/exporter/atlas_export.hpp"
#include "support/test_helpers.hpp"
#include <doctest/doctest.h>

namespace
{
    [[nodiscard]] std::vector<pixelpack::Sprite> MakeSprites()
    {
        auto hero {pixelpack::test::MakeSprite("ui/hero.png", 4, 2, 1)};
        auto button {pixelpack::test::MakeSprite("button.png", 6, 6, 2)};

        hero.sourceW = 10;
        hero.sourceH = 8;
        hero.offset = {.x = 3, .y = 1};
        button.sourceW = 6;
        button.sourceH = 6;
        button.slice = pixelpack::NineSlice {.fillX = pixelpack::SliceFill::tile, .borders = {.left = 2, .top = 1, .right = 2, .bottom = 3}, .padding = {.left = 1}};
        return {hero, button};
    }
}

TEST_CASE("ExportSpineAtlas writes every page, the trim from the bottom edge, the rotation and the splits")
{
    const auto sprites {MakeSprites()};
    const std::vector<std::string> imageNames {"atlas-0.png", "atlas-1.png"};
    const pixelpack::PackResult layout {.sheets = {{.w = 16, .h = 8}, {.w = 8, .h = 8}}, .placements = {{.isRotated = true, .rect = {1, 2, 2, 4}}, {.sheet = 1, .rect = {0, 0, 6, 6}}}};
    const auto text {pixelpack::ExportSpineAtlas({.isPremultiplied = true, .sprites = sprites, .layout = layout, .imageNames = imageNames, .trim = pixelpack::TrimMode::trim, .pixel = pixelpack::PixelFormat::rgba4444})};

    CHECK(text ==
        "atlas-0.png\nsize: 16, 8\nformat: RGBA4444\nfilter: Linear, Linear\nrepeat: none\npma: true\n"
        "ui/hero\n  bounds: 1, 2, 4, 2\n  offsets: 3, 5, 10, 8\n  rotate: 90\n"
        "\n"
        "atlas-1.png\nsize: 8, 8\nformat: RGBA4444\nfilter: Linear, Linear\nrepeat: none\npma: true\n"
        "button\n  bounds: 0, 0, 6, 6\n  split: 2, 2, 1, 3\n  pad: 1, 0, 0, 0\n");
}

TEST_CASE("ExportGodotResources writes an AtlasTexture per sprite and a StyleBoxTexture per 9-slice")
{
    const auto sprites {MakeSprites()};
    const std::vector<std::string> imageNames {"atlas-0.png", "atlas-1.png"};
    const pixelpack::PackResult layout {.sheets = {{.w = 16, .h = 8}, {.w = 8, .h = 8}}, .placements = {{.rect = {1, 2, 4, 2}}, {.sheet = 1, .rect = {0, 0, 6, 6}}}};
    const auto files {pixelpack::ExportGodotResources({.sprites = sprites, .layout = layout, .imageNames = imageNames, .dataName = "atlas", .trim = pixelpack::TrimMode::trim})};

    REQUIRE(files.size() == 2);
    CHECK(files[0].path == std::filesystem::path {"ui"} / "hero.tres");
    CHECK(files[0].text ==
        "[gd_resource type=\"AtlasTexture\" format=3]\n\n"
        "[ext_resource type=\"Texture2D\" path=\"../../atlas-0.png\" id=\"1_atlas\"]\n\n"
        "[resource]\natlas = ExtResource(\"1_atlas\")\nregion = Rect2(1, 2, 4, 2)\nmargin = Rect2(3, 1, 6, 6)\n");
    CHECK(files[1].path == "button.tres");
    CHECK(files[1].text ==
        "[gd_resource type=\"StyleBoxTexture\" format=3]\n\n"
        "[ext_resource type=\"Texture2D\" path=\"../atlas-1.png\" id=\"1_atlas\"]\n\n"
        "[resource]\ntexture = ExtResource(\"1_atlas\")\n"
        "texture_margin_left = 2.0\ntexture_margin_top = 1.0\ntexture_margin_right = 2.0\ntexture_margin_bottom = 3.0\n"
        "axis_stretch_horizontal = 1\nregion_rect = Rect2(0, 0, 6, 6)\n"
        "content_margin_left = 1.0\ncontent_margin_top = 0.0\ncontent_margin_right = 0.0\ncontent_margin_bottom = 0.0\n");
}

TEST_CASE("ExportSparrowXml writes the sprites of one sheet with the trim as negative frame offsets")
{
    auto sprites {MakeSprites()};
    sprites[1].name = "a&b.png";
    const std::vector<std::string> imageNames {"atlas-0.png", "atlas-1.png"};
    const pixelpack::PackResult layout {.sheets = {{.w = 16, .h = 8}, {.w = 8, .h = 8}}, .placements = {{.rect = {1, 2, 4, 2}}, {.sheet = 1, .rect = {0, 0, 6, 6}}}};
    const pixelpack::AtlasExport input {.sprites = sprites, .layout = layout, .imageNames = imageNames, .trim = pixelpack::TrimMode::trim};

    CHECK(pixelpack::ExportSparrowXml(input, 0) ==
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<TextureAtlas imagePath=\"atlas-0.png\">\n"
        "  <SubTexture name=\"ui/hero.png\" x=\"1\" y=\"2\" width=\"4\" height=\"2\" frameX=\"-3\" frameY=\"-1\" frameWidth=\"10\" frameHeight=\"8\"/>\n"
        "</TextureAtlas>\n");
    CHECK(pixelpack::ExportSparrowXml(input, 1).contains("<SubTexture name=\"a&amp;b.png\" x=\"0\" y=\"0\" width=\"6\" height=\"6\"/>"));
}

TEST_CASE("ExportCocosPlist writes the offset from the center, with y up, and the unrotated rectangle")
{
    const auto sprites {MakeSprites()};
    const std::vector<std::string> imageNames {"atlas.png"};
    const pixelpack::PackResult layout {.sheets = {{.w = 16, .h = 8}}, .placements = {{.isRotated = true, .rect = {1, 2, 2, 4}}, {.rect = {4, 0, 6, 6}}}};
    const auto text {pixelpack::ExportCocosPlist({.sprites = sprites, .layout = layout, .imageNames = imageNames, .trim = pixelpack::TrimMode::trim}, 0)};

    CHECK(text.contains(
        "        <key>ui/hero.png</key>\n        <dict>\n"
        "            <key>aliases</key>\n            <array/>\n"
        "            <key>spriteOffset</key>\n            <string>{0,2}</string>\n"
        "            <key>spriteSize</key>\n            <string>{4,2}</string>\n"
        "            <key>spriteSourceSize</key>\n            <string>{10,8}</string>\n"
        "            <key>textureRect</key>\n            <string>{{1,2},{4,2}}</string>\n"
        "            <key>textureRotated</key>\n            <true/>\n"));
    CHECK(text.contains("<key>spriteOffset</key>\n            <string>{0,0}</string>"));
    CHECK(text.contains("<key>size</key>\n        <string>{16,8}</string>"));
    CHECK(text.ends_with("</plist>\n"));
}
