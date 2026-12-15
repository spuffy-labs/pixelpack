#include "core/project/project.hpp"
#include "support/test_helpers.hpp"
#include <doctest/doctest.h>

TEST_CASE("LoadProject reads the sprite settings")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-sprites"};
    const auto file {dir.GetPath() / "hero.pixp"};
    pixelpack::test::WriteText(file, "trim-mode = \"trim-keep-position\"\ntrim-margin = 3\ntransparency-threshold = 20\nextrude = 2\nborder-padding = 4\npadding = 5\n");

    const auto settings {pixelpack::LoadProject(file)};

    REQUIRE(settings.has_value());
    CHECK(settings->trim.mode == pixelpack::TrimMode::keepPosition);
    CHECK(settings->trim.margin == 3);
    CHECK(settings->trim.threshold == 20);
    CHECK(settings->extrude == 2);
    CHECK(settings->pack.borderPadding == 4);
    CHECK(settings->pack.padding == 5);

    pixelpack::test::WriteText(file, "padding = 1\n");
    const auto defaults {pixelpack::LoadProject(file)};

    REQUIRE(defaults.has_value());
    CHECK(defaults->trim.mode == pixelpack::TrimMode::none);
    CHECK(defaults->trim.margin == 1);
    CHECK(defaults->trim.threshold == 1);
    CHECK(defaults->extrude == 0);

    for (const auto *text : {"trim-margin = -1\n", "transparency-threshold = 0\n", "transparency-threshold = 256\n", "extrude = -1\n", "extrude = 65\n", "border-padding = -2\n", "trim-mode = \"crop\"\n"})
    {
        pixelpack::test::WriteText(file, text);
        CHECK_FALSE(pixelpack::LoadProject(file).has_value());
    }
}

TEST_CASE("SaveProject and LoadProject round-trip the sprite settings")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-sprites-roundtrip"};
    const auto file {dir.GetPath() / "hero.pixp"};
    pixelpack::ProjectSettings saved {};
    saved.trim = {.margin = 4, .threshold = 9, .mode = pixelpack::TrimMode::polygon};
    saved.extrude = 3;
    saved.pack.borderPadding = 6;

    REQUIRE(pixelpack::SaveProject(file, saved).has_value());
    
    const auto loaded {pixelpack::LoadProject(file)};
    REQUIRE(loaded.has_value());
    CHECK(loaded->trim.mode == pixelpack::TrimMode::polygon);
    CHECK(loaded->trim.margin == 4);
    CHECK(loaded->trim.threshold == 9);
    CHECK(loaded->extrude == 3);
    CHECK(loaded->pack.borderPadding == 6);
}

TEST_CASE("SaveProject and LoadProject round-trip the sprite scales relative to the project file")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-sprite-scales"};
    const auto file {dir.GetPath() / "game" / "hero.pixp"};
    pixelpack::ProjectSettings saved {};
    saved.spriteScales = {{dir.GetPath() / "game" / "sprites" / "boss.png", 0.1}, {dir.GetPath() / "shared", 0.5}};
    std::filesystem::create_directories(file.parent_path());

    REQUIRE(pixelpack::SaveProject(file, saved).has_value());

    const auto text {pixelpack::test::ReadText(file)};
    CHECK(text.find("'sprites/boss.png' = 0.1\n") != std::string::npos);
    CHECK(text.find("'../shared' = 0.5\n") != std::string::npos);

    const auto loaded {pixelpack::LoadProject(file)};
    REQUIRE(loaded.has_value());
    CHECK(loaded->spriteScales == saved.spriteScales);
}

TEST_CASE("SaveProject and LoadProject round-trip the disabled sprites and the folder exceptions")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-disabled"};
    const auto file {dir.GetPath() / "hero.pixp"};
    const auto wip {dir.GetPath() / "sprites" / "wip"};
    pixelpack::ProjectSettings saved {};
    saved.disabledSprites = {{wip, true}, {wip / "hero.png", false}};

    REQUIRE(pixelpack::SaveProject(file, saved).has_value());

    const auto loaded {pixelpack::LoadProject(file)};
    REQUIRE(loaded.has_value());
    CHECK(loaded->disabledSprites == saved.disabledSprites);
    CHECK(pixelpack::IsSpriteDisabled(loaded->disabledSprites, wip / "boss.png"));
    CHECK_FALSE(pixelpack::IsSpriteDisabled(loaded->disabledSprites, wip / "hero.png"));
    CHECK_FALSE(pixelpack::IsSpriteDisabled(loaded->disabledSprites, dir.GetPath() / "sprites" / "ok.png"));

    pixelpack::test::WriteText(file, "[disabled-sprites]\n\"a.png\" = 1\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());
}

TEST_CASE("LoadProject rejects sprite scales outside the range")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-sprite-scales-errors"};
    const auto file {dir.GetPath() / "hero.pixp"};

    for (const auto *text : {"[sprite-scales]\n\"a.png\" = 0\n", "[sprite-scales]\n\"a.png\" = 1.5\n", "[sprite-scales]\n\"a.png\" = \"half\"\n", "sprite-scales = 0.5\n"})
    {
        pixelpack::test::WriteText(file, text);
        CHECK_FALSE(pixelpack::LoadProject(file).has_value());
    }
}

TEST_CASE("FindSpriteRule picks the rule closest to the sprite")
{
    const std::filesystem::path root {std::filesystem::temp_directory_path() / "pixelpack-scales"};
    const pixelpack::SpriteScales scales {{root, 0.5}, {root / "sub" / "c.png", 1.0}};

    CHECK(pixelpack::FindSpriteRule(scales, root / "sub" / "b.png")->second == 0.5);
    CHECK(pixelpack::FindSpriteRule(scales, root / "sub" / "c.png")->second == 1.0);
    CHECK(pixelpack::FindSpriteRule(scales, root / "sub" / ".." / "a.png")->second == 0.5);
    CHECK(pixelpack::FindSpriteRule(scales, root.parent_path() / "other.png") == scales.end());
}

TEST_CASE("SaveProject and LoadProject round-trip the 9-slices")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-sprite-slices"};
    const auto file {dir.GetPath() / "game" / "hero.pixp"};
    const pixelpack::NineSlice button {.middleW = 16, .fillX = pixelpack::SliceFill::tile, .borders = {.left = 4, .top = 3, .right = 2, .bottom = 1}, .padding = {.left = 6, .top = 5, .right = 6, .bottom = 5}};
    pixelpack::ProjectSettings saved {};
    saved.spriteSlices = {{dir.GetPath() / "game" / "ui", pixelpack::NineSlice {.borders = {.left = 8, .top = 8, .right = 8, .bottom = 8}}}, {dir.GetPath() / "game" / "ui" / "button.png", button}, {dir.GetPath() / "game" / "ui" / "logo.png", std::nullopt}};
    std::filesystem::create_directories(file.parent_path());

    REQUIRE(pixelpack::SaveProject(file, saved).has_value());

    const auto text {pixelpack::test::ReadText(file)};
    CHECK(text.find("'ui/logo.png' = false") != std::string::npos);
    CHECK(text.find("borders = [ 4, 3, 2, 1 ]") != std::string::npos);
    CHECK(text.find("middle = [ 16, 0 ]") != std::string::npos);

    const auto loaded {pixelpack::LoadProject(file)};
    REQUIRE(loaded.has_value());
    CHECK(loaded->spriteSlices == saved.spriteSlices);
    CHECK(pixelpack::FindNineSlice(loaded->spriteSlices, dir.GetPath() / "game" / "ui" / "panel.png")->borders.left == 8);
    CHECK_FALSE(pixelpack::FindNineSlice(loaded->spriteSlices, dir.GetPath() / "game" / "ui" / "logo.png").has_value());
}

TEST_CASE("LoadProject rejects invalid 9-slices")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-sprite-slices-errors"};
    const auto file {dir.GetPath() / "hero.pixp"};

    for (const auto *text : {"[sprite-slices]\n\"a.png\" = true\n", "[sprite-slices.\"a.png\"]\nfill-x = \"tile\"\n", "[sprite-slices.\"a.png\"]\nborders = [1, 2, 3]\n", "[sprite-slices.\"a.png\"]\nborders = [1, 2, 3, -4]\n", "[sprite-slices.\"a.png\"]\nborders = [1, 2, 3, 4]\nfill-y = \"wrap\"\n", "[sprite-slices.\"a.png\"]\nborders = [1, 2, 3, 4]\nsize = 3\n", "[sprite-slices.\"a.png\"]\nborders = [1, 2, 3, 4]\nmiddle = [1]\n", "[sprite-slices.\"a.png\"]\nborders = [1, 2, 3, 4]\nmiddle = [1, -2]\n"})
    {
        pixelpack::test::WriteText(file, text);
        CHECK_FALSE(pixelpack::LoadProject(file).has_value());
    }
}

TEST_CASE("ComputePackedSize matches the sprite scale and the 9-slice middle")
{
    const std::filesystem::path root {std::filesystem::temp_directory_path() / "pixelpack-packed-size"};
    pixelpack::ProjectSettings settings {};
    settings.scale = 50;
    settings.spriteSlices = {{root / "frame.png", pixelpack::NineSlice {.middleW = 4, .middleH = 0, .borders = {.left = 10, .top = 20, .right = 10, .bottom = 20}}}};

    const auto sliced {pixelpack::ComputePackedSize(settings, root / "frame.png", 100, 200)};
    const auto plain {pixelpack::ComputePackedSize(settings, root / "plain.png", 100, 200)};
    CHECK(sliced.w == 12);
    CHECK(sliced.h == 100);
    CHECK(plain.w == 50);
    CHECK(plain.h == 100);
}
