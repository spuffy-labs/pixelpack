#include "core/pipeline/pipeline.hpp"
#include "support/pipeline_fixtures.hpp"
#include <nlohmann/json.hpp>

namespace
{
    using pixelpack::test::MakeProjectSettings;
    using pixelpack::test::WriteSampleSprites;
    using pixelpack::test::WriteSprite;

    void WriteBlock(const std::filesystem::path &path, const int w, const int h, const int left, const int top, const int right, const int bottom, const std::uint8_t value)
    {
        auto image {pixelpack::test::MakeImage(w, h, 0)};

        for (int y {top}; y <= bottom; ++y)
        {
            for (int x {left}; x <= right; ++x)
            {
                const auto idx {pixelpack::ComputePixelOffset(w, x, y)};
                image.pixels[idx] = value;
                image.pixels[idx + pixelpack::kAlphaChannel] = 255;
            }
        }

        std::filesystem::create_directories(path.parent_path());
        REQUIRE(pixelpack::WriteTexture(image, path).has_value());
    }
}

TEST_CASE("BuildAtlas scales the sprites")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-scale"};
    WriteSampleSprites(dir.GetPath() / "in");
    pixelpack::ProjectSettings settings {.smartFolders = {dir.GetPath() / "in"}};
    settings.scale = 50;

    const auto built {pixelpack::BuildAtlas(settings)};
    REQUIRE(built.has_value());
    CHECK(built->sprites[0].image.w == 4);
    CHECK(built->sprites[1].image.w == 2);

    settings.scale = 0;
    CHECK_FALSE(pixelpack::BuildAtlas(settings).has_value());
    settings.scale = 101;
    CHECK_FALSE(pixelpack::BuildAtlas(settings).has_value());
}

TEST_CASE("RunPack scales single sprites and folders and writes the factor to the frame")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-sprite-scale"};
    WriteSprite(dir.GetPath() / "in" / "a.png", 100, 100, 10);
    WriteSprite(dir.GetPath() / "in" / "sub" / "b.png", 40, 20, 20);
    WriteSprite(dir.GetPath() / "in" / "sub" / "c.png", 30, 30, 30);
    
    auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "out" / "atlas")};
    settings.scale = 50;
    settings.layout = pixelpack::JsonLayout::hash;
    settings.spriteScales = {{dir.GetPath() / "in" / "a.png", 0.1}, {dir.GetPath() / "in" / "sub", 0.5}, {dir.GetPath() / "in" / "sub" / "c.png", 1.0}};

    REQUIRE(pixelpack::RunPack(settings).has_value());

    const auto json = nlohmann::json::parse(pixelpack::test::ReadText(dir.GetPath() / "out" / "atlas.json"));
    const auto &frames {json["frames"]};
    CHECK(frames["a.png"]["frame"]["w"] == 5);
    CHECK(frames["a.png"]["sourceSize"]["w"] == 5);
    CHECK(frames["a.png"]["scale"] == 0.1);
    CHECK(frames["sub/b.png"]["frame"]["w"] == 10);
    CHECK(frames["sub/b.png"]["scale"] == 0.5);
    CHECK(frames["sub/c.png"]["frame"]["w"] == 15);
    CHECK_FALSE(frames["sub/c.png"].contains("scale"));
    CHECK(json["meta"]["scale"] == "0.5");

    settings.spriteScales = {{dir.GetPath() / "in" / "a.png", 0.0}};
    CHECK_FALSE(pixelpack::BuildAtlas(settings).has_value());
}

TEST_CASE("RunPack replaces disabled sprites with a magenta placeholder that keeps their size")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-disabled"};
    const auto input {dir.GetPath() / "in"};
    WriteSprite(input / "a.png", 8, 8, 10);
    WriteSprite(input / "sub" / "b.png", 6, 4, 20);
    WriteSprite(input / "sub" / "c.png", 4, 4, 30);
    WriteSprite(input / "sub" / "d.png", 5, 5, 40);

    auto settings {MakeProjectSettings(input, dir.GetPath() / "out" / "atlas")};
    settings.layout = pixelpack::JsonLayout::hash;
    settings.extrude = 1;
    settings.stack.shouldStackIdentical = true;
    settings.disabledSprites = {{input / "sub", true}, {input / "sub" / "c.png", false}};

    const auto built {pixelpack::BuildAtlas(settings)};
    REQUIRE(built.has_value());
    const auto report {pixelpack::WriteAtlas(*built, settings)};
    REQUIRE(report.has_value());
    CHECK(report->spriteCount == 2);
    CHECK(report->disabledCount == 2);
    CHECK(report->stackedCount == 0);

    const auto json = nlohmann::json::parse(pixelpack::test::ReadText(report->dataPaths[0]));
    const auto &frames {json["frames"]};
    REQUIRE(frames.size() == 4);

    const auto &placeholder {frames["sub/b.png"]};
    CHECK(placeholder["frame"]["w"] == 1);
    CHECK(placeholder["frame"]["h"] == 1);
    CHECK(placeholder["trimmed"] == true);
    CHECK(placeholder["placeholder"] == true);
    CHECK(placeholder["spriteSourceSize"] == nlohmann::json {{"x", 0}, {"y", 0}, {"w", 6}, {"h", 4}});
    CHECK(placeholder["sourceSize"] == nlohmann::json {{"w", 6}, {"h", 4}});
    CHECK(frames["sub/d.png"]["frame"] == placeholder["frame"]);
    CHECK_FALSE(frames["sub/c.png"].contains("placeholder"));

    const auto &atlas {built->images[0]};
    const int x {placeholder["frame"]["x"]};
    const int y {placeholder["frame"]["y"]};

    for (int dy {-1}; dy <= 1; ++dy)
    {
        for (int dx {-1}; dx <= 1; ++dx)
        {
            const auto *const pixel {atlas.pixels.data() + pixelpack::ComputePixelOffset(atlas.w, x + dx, y + dy)};
            CHECK(std::vector<std::uint8_t>(pixel, pixel + pixelpack::kChannelCount) == std::vector<std::uint8_t> {255, 0, 255, 255});
        }
    }
}

TEST_CASE("BuildAtlas removes disabled sprites in the remove mode")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-disabled-remove"};
    const auto input {dir.GetPath() / "in"};
    WriteSprite(input / "a.png", 8, 8, 10);
    WriteSprite(input / "b.png", 6, 4, 20);

    auto settings {MakeProjectSettings(input, dir.GetPath() / "out" / "atlas")};
    settings.disabledMode = pixelpack::DisabledMode::remove;
    settings.disabledSprites = {{input / "b.png", true}};

    const auto built {pixelpack::BuildAtlas(settings)};
    REQUIRE(built.has_value());
    REQUIRE(built->sprites.size() == 1);
    CHECK(built->sprites[0].name == "a.png");
    CHECK(built->disabledCount == 1);

    settings.disabledSprites = {{input, true}};
    const auto empty {pixelpack::BuildAtlas(settings)};
    REQUIRE_FALSE(empty.has_value());
    CHECK(empty.error() == "every sprite is disabled");

    settings.disabledMode = pixelpack::DisabledMode::placeholder;
    const auto onlyPlaceholders {pixelpack::BuildAtlas(settings)};
    REQUIRE(onlyPlaceholders.has_value());
    CHECK(onlyPlaceholders->sprites.size() == 2);
}

TEST_CASE("RunPack stores identical sprites once and exports the stack")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-stack"};
    WriteSprite(dir.GetPath() / "in" / "a.png", 8, 8, 10);
    WriteSprite(dir.GetPath() / "in" / "b.png", 8, 8, 10);
    WriteSprite(dir.GetPath() / "in" / "c.png", 4, 4, 20);
    
    auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "out" / "atlas")};
    const auto plain {pixelpack::BuildAtlas(settings)};
    settings.stack.shouldStackIdentical = true;
    const auto built {pixelpack::BuildAtlas(settings)};
    const auto report {pixelpack::WriteAtlas(*built, settings)};

    REQUIRE(plain.has_value());
    REQUIRE(built.has_value());
    REQUIRE(report.has_value());
    CHECK(plain->layout.sheets[0].w * plain->layout.sheets[0].h > built->layout.sheets[0].w * built->layout.sheets[0].h);
    CHECK(built->links[1].master == 0);
    CHECK(built->layout.placements[1].rect == built->layout.placements[0].rect);
    CHECK(report->stackedCount == 1);

    const auto json = nlohmann::json::parse(pixelpack::test::ReadText(report->dataPaths[0]));
    REQUIRE(json["frames"].size() == 3);
    CHECK(json["frames"][1]["stack"]["of"] == "a.png");
    CHECK_FALSE(json["frames"][0].contains("stack"));
}

TEST_CASE("RunPack stacks flipped and rotated sprites")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-stack-flipped"};
    auto image {pixelpack::test::MakeImage(6, 3, 0)};

    for (std::size_t idx {0}; idx < image.pixels.size(); ++idx)
    {
        image.pixels[idx] = static_cast<std::uint8_t>(idx * 3 + 1);
    }

    std::filesystem::create_directories(dir.GetPath() / "in");
    REQUIRE(pixelpack::WriteTexture(image, dir.GetPath() / "in" / "a.png").has_value());
    REQUIRE(pixelpack::WriteTexture(pixelpack::ApplyTransform(image, {.turns = 0, .isFlipped = true}), dir.GetPath() / "in" / "b.png").has_value());
    REQUIRE(pixelpack::WriteTexture(pixelpack::ApplyTransform(image, {.turns = 1, .isFlipped = false}), dir.GetPath() / "in" / "c.png").has_value());

    auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "atlas")};
    CHECK(pixelpack::BuildAtlas(settings)->links[1].master == 1);
    settings.stack.shouldStackFlipped = true;
    CHECK(pixelpack::BuildAtlas(settings)->links[1].master == 0);
    CHECK(pixelpack::BuildAtlas(settings)->links[2].master == 2);
    settings.stack.shouldStackRotated = true;
    
    const auto built {pixelpack::BuildAtlas(settings)};
    REQUIRE(built.has_value());
    CHECK(built->links[1].master == 0);
    CHECK(built->links[2].master == 0);
    CHECK(built->layout.sheets.size() == 1);
}

TEST_CASE("RunPack writes Spine and Godot data and packs apart the copies they cannot flip")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-data-formats"};
    auto image {pixelpack::test::MakeImage(6, 3, 0)};

    for (std::size_t idx {0}; idx < image.pixels.size(); ++idx)
    {
        image.pixels[idx] = static_cast<std::uint8_t>(idx * 3 + 1);
    }

    std::filesystem::create_directories(dir.GetPath() / "in" / "ui");
    REQUIRE(pixelpack::WriteTexture(image, dir.GetPath() / "in" / "a.png").has_value());
    REQUIRE(pixelpack::WriteTexture(pixelpack::ApplyTransform(image, {.turns = 0, .isFlipped = true}), dir.GetPath() / "in" / "ui" / "b.png").has_value());

    auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "atlas")};
    settings.stack.shouldStackFlipped = true;

    settings.dataFormat = pixelpack::DataFormat::spine;
    const auto spine {pixelpack::RunPack(settings)};
    REQUIRE(spine.has_value());
    CHECK(spine->stackedCount == 0);
    REQUIRE(spine->dataPaths == std::vector {dir.GetPath() / "atlas.atlas"});

    const auto text {pixelpack::test::ReadText(spine->dataPaths[0])};
    CHECK(text.starts_with("atlas.png\n"));
    CHECK(text.contains("\na\n  bounds: "));
    CHECK(text.contains("\nui/b\n  bounds: "));

    settings.dataFormat = pixelpack::DataFormat::godot;
    const auto godot {pixelpack::RunPack(settings)};
    REQUIRE(godot.has_value());
    REQUIRE(godot->dataPaths == std::vector {dir.GetPath() / "atlas"});
    CHECK(pixelpack::test::ReadText(dir.GetPath() / "atlas" / "a.tres").contains("path=\"../atlas.png\""));
    CHECK(pixelpack::test::ReadText(dir.GetPath() / "atlas" / "ui" / "b.tres").contains("path=\"../../atlas.png\""));
}

TEST_CASE("BuildAtlas keeps the 9-slices upright for Spine")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-upright-slices"};
    WriteSprite(dir.GetPath() / "in" / "bar.png", 12, 2, 10);
    auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "atlas")};
    settings.pack.maxW = 4;
    settings.pack.maxH = 16;
    settings.pack.canRotate = true;
    settings.spriteSlices = {{dir.GetPath() / "in" / "bar.png", pixelpack::NineSlice {.borders = {.left = 3, .right = 3}}}};

    CHECK(pixelpack::BuildAtlas(settings).has_value());
    settings.dataFormat = pixelpack::DataFormat::spine;
    CHECK_FALSE(pixelpack::BuildAtlas(settings).has_value());
}

TEST_CASE("BuildAtlas trims the sprites and remembers the original size")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-trim"};
    WriteBlock(dir.GetPath() / "in" / "a.png", 10, 8, 3, 2, 5, 4, 50);
    pixelpack::ProjectSettings settings {.smartFolders = {dir.GetPath() / "in"}};

    CHECK(pixelpack::BuildAtlas(settings)->sprites[0].image.w == 10);
    settings.trim.mode = pixelpack::TrimMode::trim;
    
    const auto built {pixelpack::BuildAtlas(settings)};
    REQUIRE(built.has_value());
    CHECK(built->sprites[0].image.w == 5);
    CHECK(built->sprites[0].image.h == 5);
    CHECK(built->sprites[0].offset == pixelpack::Point {.x = 2, .y = 1});
    CHECK(built->sprites[0].sourceW == 10);
    CHECK(built->sprites[0].sourceH == 8);
    CHECK(built->layout.placements[0].rect.w == 5);

    settings.trim.margin = 2;
    settings.trim.threshold = 255;
    CHECK(pixelpack::BuildAtlas(settings)->sprites[0].image.w == 7);

    settings.trim.threshold = 0;
    CHECK_FALSE(pixelpack::BuildAtlas(settings).has_value());
}

TEST_CASE("RunPack exports the trim data in the chosen mode")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-trim-json"};
    WriteBlock(dir.GetPath() / "in" / "a.png", 10, 8, 3, 2, 5, 4, 50);
    auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "atlas")};
    settings.trim.mode = pixelpack::TrimMode::keepPosition;

    const auto report {pixelpack::RunPack(settings)};
    REQUIRE(report.has_value());

    const auto json = nlohmann::json::parse(pixelpack::test::ReadText(report->dataPaths[0]));
    CHECK(json["frames"][0]["sourceSize"]["w"] == 5);
    CHECK(json["frames"][0]["spriteSourceSize"]["x"] == 2);
    CHECK(json["frames"][0]["trimmed"] == true);
}

TEST_CASE("Sprites with the same visible pixels are stacked even when their offsets differ")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-trim-stack"};
    WriteBlock(dir.GetPath() / "in" / "a.png", 10, 8, 3, 2, 5, 4, 50);
    WriteBlock(dir.GetPath() / "in" / "b.png", 12, 12, 6, 7, 8, 9, 50);
    auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "atlas")};
    settings.trim.mode = pixelpack::TrimMode::trim;
    settings.stack.shouldStackIdentical = true;

    const auto report {pixelpack::RunPack(settings)};
    REQUIRE(report.has_value());
    CHECK(report->stackedCount == 1);

    const auto json = nlohmann::json::parse(pixelpack::test::ReadText(report->dataPaths[0]));
    CHECK(json["frames"][0]["spriteSourceSize"]["x"] == 2);
    CHECK(json["frames"][1]["spriteSourceSize"]["x"] == 5);
    CHECK(json["frames"][1]["sourceSize"]["w"] == 12);
    CHECK(json["frames"][1]["stack"]["of"] == "a.png");
}

TEST_CASE("BuildAtlas extrudes the sprites and keeps the border padding")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-extrude"};
    WriteBlock(dir.GetPath() / "in" / "a.png", 4, 4, 0, 0, 3, 3, 90);
    pixelpack::ProjectSettings settings {.smartFolders = {dir.GetPath() / "in"}};
    settings.extrude = 2;
    settings.pack.borderPadding = 3;

    const auto built {pixelpack::BuildAtlas(settings)};
    REQUIRE(built.has_value());

    const auto &rect {built->layout.placements[0].rect};
    const auto &atlas {built->images[0]};
    CHECK(rect.w == 4);
    CHECK(rect.x >= 5);
    CHECK(rect.y >= 5);
    CHECK(atlas.w >= 4 + 2 * 5);
    CHECK(atlas.pixels[pixelpack::ComputePixelOffset(atlas.w, rect.x - 2, rect.y - 2)] == 90);
    CHECK(atlas.pixels[pixelpack::ComputePixelOffset(atlas.w, rect.x + rect.w + 1, rect.y + rect.h + 1)] == 90);
    CHECK(atlas.pixels[pixelpack::ComputePixelOffset(atlas.w, 0, 0)] == 0);

    settings.extrude = 65;
    CHECK_FALSE(pixelpack::BuildAtlas(settings).has_value());
}

TEST_CASE("The polygon outline trim mode exports a mesh with any placing method")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-outline"};
    WriteBlock(dir.GetPath() / "in" / "a.png", 10, 8, 3, 2, 5, 4, 50);
    pixelpack::ProjectSettings settings {.smartFolders = {dir.GetPath() / "in"}};
    settings.trim.mode = pixelpack::TrimMode::polygon;

    const auto built {pixelpack::BuildAtlas(settings)};
    REQUIRE(built.has_value());
    CHECK(built->sprites[0].hull.size() >= 4);
    CHECK(built->images[0].pixels[pixelpack::ComputePixelOffset(built->images[0].w, 0, 0)] == 0);
    settings.trim.mode = pixelpack::TrimMode::none;
    settings.pack.method = pixelpack::PlacingMethod::polygon;

    const auto forced {pixelpack::BuildAtlas(settings)};
    REQUIRE(forced.has_value());
    CHECK(forced->sprites[0].image.w == 5);
    CHECK(pixelpack::GetEffectiveTrimMode(settings) == pixelpack::TrimMode::polygon);
}

TEST_CASE("RunPack keeps 9-slice sprites whole, compresses them and writes the borders")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-nine-slice"};
    WriteBlock(dir.GetPath() / "in" / "button.png", 20, 10, 2, 2, 17, 7, 40);
    WriteBlock(dir.GetPath() / "in" / "icon.png", 20, 10, 2, 2, 17, 7, 40);
    auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "out" / "atlas")};
    settings.layout = pixelpack::JsonLayout::hash;
    settings.trim = {.margin = 0, .mode = pixelpack::TrimMode::trim};
    settings.scale = 50;
    settings.scaleMode = pixelpack::ScaleMode::nearest;
    settings.spriteSlices = {{dir.GetPath() / "in" / "button.png", pixelpack::NineSlice {.middleW = 1, .middleH = 1, .fillY = pixelpack::SliceFill::tile, .borders = {.left = 4, .top = 4, .right = 4, .bottom = 4}, .padding = {.left = 2}}}};

    REQUIRE(pixelpack::RunPack(settings).has_value());

    const auto json = nlohmann::json::parse(pixelpack::test::ReadText(dir.GetPath() / "out" / "atlas.json"));
    const auto &button {json["frames"]["button.png"]};
    CHECK(button["frame"]["w"] == 5);
    CHECK(button["frame"]["h"] == 5);
    CHECK(button["nineSlice"]["size"] == nlohmann::json {{"w", 10}, {"h", 5}});
    CHECK(button["trimmed"] == false);
    CHECK(button["nineSlice"]["borders"] == nlohmann::json {{"left", 2}, {"top", 2}, {"right", 2}, {"bottom", 2}});
    CHECK(button["nineSlice"]["fill"] == nlohmann::json {{"x", "stretch"}, {"y", "tile"}});
    CHECK(button["nineSlice"]["padding"]["left"] == 1);
    CHECK(json["frames"]["icon.png"]["trimmed"] == true);
    CHECK_FALSE(json["frames"]["icon.png"].contains("nineSlice"));

    settings.spriteSlices = {{dir.GetPath() / "in" / "button.png", pixelpack::NineSlice {.borders = {.left = 12, .right = 12}}}};
    CHECK_FALSE(pixelpack::BuildAtlas(settings).has_value());
}
