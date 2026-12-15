#include "core/project/project.hpp"
#include "support/test_helpers.hpp"
#include <doctest/doctest.h>

TEST_CASE("LoadProject reads every key and resolves paths next to the project file")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-all"};
    const auto file {dir.GetPath() / "game" / "hero.pixp"};
    pixelpack::test::WriteText(file, "smart-folders = [\"sprites\", \"ui/icons\"]\noutput = \"build/atlas\"\nmax-size = 2048\npadding = 2\nformat = \"hash\"\n");

    const auto settings {pixelpack::LoadProject(file)};
    REQUIRE(settings.has_value());
    REQUIRE(settings->smartFolders.size() == 2);
    CHECK(settings->smartFolders[0] == dir.GetPath() / "game" / "sprites");
    CHECK(settings->smartFolders[1] == dir.GetPath() / "game" / "ui/icons");
    CHECK(settings->output == dir.GetPath() / "game" / "build/atlas");
    CHECK(settings->pack.maxW == 2048);
    CHECK(settings->pack.padding == 2);
    CHECK(settings->layout == pixelpack::JsonLayout::hash);
}

TEST_CASE("LoadProject rejects the old single input key")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-legacy"};
    const auto file {dir.GetPath() / "hero.pixp"};
    pixelpack::test::WriteText(file, "input = \"sprites\"\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());
}

TEST_CASE("LoadProject keeps the defaults and writes the output next to the project file")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-defaults"};
    const auto file {dir.GetPath() / "hero.pixp"};
    pixelpack::test::WriteText(file, "padding = 1\n");

    const auto settings {pixelpack::LoadProject(file)};
    REQUIRE(settings.has_value());
    CHECK(settings->pack.padding == 1);
    CHECK(settings->pack.maxW == pixelpack::kDefaultMaxAtlasSize);
    CHECK(settings->layout == pixelpack::JsonLayout::array);
    CHECK(settings->smartFolders.empty());
    CHECK(settings->output == dir.GetPath() / "hero");
}

TEST_CASE("MoveProjectOutput names the output after the project unless it was chosen")
{
    const std::filesystem::path project {"game/hero.pixp"};

    CHECK(pixelpack::MoveProjectOutput({}, std::nullopt, project) == "game/hero");
    CHECK(pixelpack::MoveProjectOutput("game/atlas", std::nullopt, project) == "game/hero");
    CHECK(pixelpack::MoveProjectOutput("game/hero", project, "game/villain.pixp") == "game/villain");
    CHECK(pixelpack::MoveProjectOutput("game/hero", project, "other/villain.pixp") == "other/villain");
    CHECK(pixelpack::MoveProjectOutput("game/atlas", project, "game/villain.pixp") == "game/atlas");
    CHECK(pixelpack::MoveProjectOutput("game/atlas", project, "other/villain.pixp") == "other/atlas");
    CHECK(pixelpack::MoveProjectOutput("build/hero", project, "other/villain.pixp") == "build/hero");
}

TEST_CASE("SaveProject and LoadProject round-trip the settings")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-roundtrip"};
    const auto file {dir.GetPath() / "game" / "hero.pixp"};
    const pixelpack::ProjectSettings saved
    {
        .pack = {.maxW = 1024, .maxH = 2048, .fixedW = 512, .padding = 3, .shouldForceSquare = true, .constraint = pixelpack::SizeConstraint::multipleOf4},
        .layout = pixelpack::JsonLayout::hash,
        .dataFormat = pixelpack::DataFormat::godot,
        .smartFolders = {dir.GetPath() / "game" / "sprites", dir.GetPath() / "shared" / "ui"},
        .output = dir.GetPath() / "game" / "build" / "atlas"
    };

    std::filesystem::create_directories(file.parent_path());
    REQUIRE(pixelpack::SaveProject(file, saved).has_value());
    
    const auto loaded {pixelpack::LoadProject(file)};
    REQUIRE(loaded.has_value());
    CHECK(loaded->pack.maxW == 1024);
    CHECK(loaded->pack.maxH == 2048);
    CHECK(loaded->pack.fixedW == 512);
    CHECK(loaded->pack.fixedH == 0);
    CHECK(loaded->pack.constraint == pixelpack::SizeConstraint::multipleOf4);
    CHECK(loaded->pack.shouldForceSquare);
    CHECK(loaded->pack.padding == 3);
    CHECK(loaded->layout == pixelpack::JsonLayout::hash);
    CHECK(loaded->dataFormat == pixelpack::DataFormat::godot);
    CHECK(loaded->smartFolders == saved.smartFolders);
    CHECK(loaded->output == saved.output);
}

TEST_CASE("SaveProject stores paths relative to the project file")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-relative"};
    const auto file {dir.GetPath() / "hero.pixp"};
    const pixelpack::ProjectSettings settings {.smartFolders = {dir.GetPath() / "sprites"}, .output = dir.GetPath() / "build" / "atlas"};

    REQUIRE(pixelpack::SaveProject(file, settings).has_value());

    const auto text {pixelpack::test::ReadText(file)};
    CHECK(text.find("sprites") != std::string::npos);
    CHECK(text.find("build/atlas") != std::string::npos);
    CHECK(text.find(dir.GetPath().generic_string()) == std::string::npos);
}

TEST_CASE("SaveProject leaves out the default output, so renaming the project file renames the export")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-rename"};
    const auto file {dir.GetPath() / "untitled.pixp"};
    const auto renamed {dir.GetPath() / "hero.pixp"};

    REQUIRE(pixelpack::SaveProject(file, {.output = dir.GetPath() / "untitled"}).has_value());
    CHECK_FALSE(pixelpack::test::ReadText(file).contains("output"));

    std::filesystem::rename(file, renamed);
    const auto loaded {pixelpack::LoadProject(renamed)};
    REQUIRE(loaded.has_value());
    CHECK(loaded->output == dir.GetPath() / "hero");
}

TEST_CASE("SaveProject reports an unwritable path")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-unwritable"};
    CHECK_FALSE(pixelpack::SaveProject(dir.GetPath() / "missing" / "hero.pixp", {}).has_value());
}

TEST_CASE("LoadProject reports invalid project files")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-errors"};
    const auto file {dir.GetPath() / "hero.pixp"};

    pixelpack::test::WriteText(file, "padding = \"two\"\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());

    pixelpack::test::WriteText(file, "max_size = 10\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());

    pixelpack::test::WriteText(file, "format = \"xml\"\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());

    pixelpack::test::WriteText(file, "padding = = 1\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());

    pixelpack::test::WriteText(file, "smart-folders = \"sprites\"\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());

    pixelpack::test::WriteText(file, "smart-folders = [1, 2]\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());

    CHECK_FALSE(pixelpack::LoadProject(dir.GetPath() / "missing.pixp").has_value());
}

TEST_CASE("LimitToDataFormat turns off only what the data format cannot describe")
{
    pixelpack::ProjectSettings settings {.pack = {.canRotate = true, .method = pixelpack::PlacingMethod::polygon}, .stack = {.shouldStackIdentical = true, .shouldStackFlipped = true, .shouldStackRotated = true}};

    CHECK(pixelpack::LimitToDataFormat(settings).pack.method == pixelpack::PlacingMethod::polygon);

    settings.dataFormat = pixelpack::DataFormat::spine;
    const auto spine {pixelpack::LimitToDataFormat(settings)};
    CHECK(spine.pack.canRotate);
    CHECK(spine.pack.method == pixelpack::PlacingMethod::maxRects);
    CHECK(spine.trim.mode == pixelpack::TrimMode::trim);
    CHECK(spine.stack.shouldStackIdentical);
    CHECK_FALSE(spine.stack.shouldStackFlipped);
    CHECK_FALSE(spine.stack.shouldStackRotated);

    settings.dataFormat = pixelpack::DataFormat::godot;
    settings.pack.method = pixelpack::PlacingMethod::maxRects;
    settings.trim.mode = pixelpack::TrimMode::keepPosition;
    
    const auto godot {pixelpack::LimitToDataFormat(settings)};
    CHECK_FALSE(godot.pack.canRotate);
    CHECK(godot.trim.mode == pixelpack::TrimMode::trim);

    settings.spriteSlices = {{"ui", pixelpack::NineSlice {}}};
    settings.dataFormat = pixelpack::DataFormat::sparrow;
    const auto sparrow {pixelpack::LimitToDataFormat(settings)};
    CHECK_FALSE(sparrow.pack.canRotate);
    CHECK(sparrow.spriteSlices.empty());
    settings.dataFormat = pixelpack::DataFormat::phaser;
    CHECK_FALSE(pixelpack::LimitToDataFormat(settings).spriteSlices.empty());
    CHECK_FALSE(pixelpack::ParseDataFormat("unity").has_value());
}

TEST_CASE("ParseJsonLayout accepts array and hash only")
{
    CHECK(pixelpack::ParseJsonLayout("array") == pixelpack::JsonLayout::array);
    CHECK(pixelpack::ParseJsonLayout("hash") == pixelpack::JsonLayout::hash);
    CHECK_FALSE(pixelpack::ParseJsonLayout("xml").has_value());
}

TEST_CASE("LoadProject reads the size settings")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-sizes"};
    const auto file {dir.GetPath() / "hero.pixp"};
    pixelpack::test::WriteText(file, "max-size = 1024\nmax-height = 512\nfixed-width = 300\nsize-constraint = \"power-of-2\"\nforce-square = true\n");

    const auto settings {pixelpack::LoadProject(file)};
    REQUIRE(settings.has_value());
    CHECK(settings->pack.maxW == 1024);
    CHECK(settings->pack.maxH == 512);
    CHECK(settings->pack.fixedW == 300);
    CHECK(settings->pack.fixedH == 0);
    CHECK(settings->pack.constraint == pixelpack::SizeConstraint::powerOfTwo);
    CHECK(settings->pack.shouldForceSquare);

    pixelpack::test::WriteText(file, "size-constraint = \"round\"\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());
}

TEST_CASE("ParseSizeConstraint accepts the three constraints only")
{
    CHECK(pixelpack::ParseSizeConstraint("any") == pixelpack::SizeConstraint::any);
    CHECK(pixelpack::ParseSizeConstraint("multiple-of-4") == pixelpack::SizeConstraint::multipleOf4);
    CHECK(pixelpack::ParseSizeConstraint("power-of-2") == pixelpack::SizeConstraint::powerOfTwo);
    CHECK_FALSE(pixelpack::ParseSizeConstraint("round").has_value());
}

TEST_CASE("LoadProject reads the texture settings")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-texture"};
    const auto file {dir.GetPath() / "hero.pixp"};
    pixelpack::test::WriteText(file, "texture-format = \"jpeg\"\npixel-format = \"rgb565\"\ncompression = 75\ntransparency = \"bleed\"\n");

    const auto settings {pixelpack::LoadProject(file)};

    REQUIRE(settings.has_value());
    CHECK(settings->texture.format == pixelpack::TextureFormat::jpeg);
    CHECK(settings->texture.pixel == pixelpack::PixelFormat::rgb565);
    CHECK(settings->texture.compression == 75);
    CHECK(settings->texture.transparency == pixelpack::Transparency::bleed);

    pixelpack::test::WriteText(file, "texture-format = \"jpeg\"\n");
    
    const auto adapted {pixelpack::LoadProject(file)};
    REQUIRE(adapted.has_value());
    CHECK(adapted->texture.pixel != pixelpack::PixelFormat::rgba8888);
    CHECK(pixelpack::ValidateTexture(adapted->texture).has_value());

    pixelpack::test::WriteText(file, "texture-format = \"jpeg\"\npixel-format = \"rgba8888\"\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());

    pixelpack::test::WriteText(file, "texture-format = \"jpeg\"\npixel-format = \"rgb888\"\n");
    const auto defaults {pixelpack::LoadProject(file)};
    REQUIRE(defaults.has_value());
    CHECK(defaults->texture.compression == 90);

    pixelpack::test::WriteText(file, "compression = 12\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());

    pixelpack::test::WriteText(file, "texture-format = \"gif\"\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());

    pixelpack::test::WriteText(file, "transparency = \"none\"\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());
}

TEST_CASE("SaveProject and LoadProject round-trip the texture settings")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-texture-roundtrip"};
    const auto file {dir.GetPath() / "hero.pixp"};
    pixelpack::ProjectSettings saved {};
    saved.texture = {.compression = 60, .format = pixelpack::TextureFormat::jpeg, .pixel = pixelpack::PixelFormat::gray, .transparency = pixelpack::Transparency::premultiply};

    REQUIRE(pixelpack::SaveProject(file, saved).has_value());
    
    const auto loaded {pixelpack::LoadProject(file)};
    REQUIRE(loaded.has_value());
    CHECK(loaded->texture.format == pixelpack::TextureFormat::jpeg);
    CHECK(loaded->texture.pixel == pixelpack::PixelFormat::gray);
    CHECK(loaded->texture.compression == 60);
    CHECK(loaded->texture.transparency == pixelpack::Transparency::premultiply);
}

TEST_CASE("LoadProject reads the layout settings")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-layout"};
    const auto file {dir.GetPath() / "hero.pixp"};
    pixelpack::test::WriteText(file, "scale = 50\nscale-mode = \"lanczos\"\nplacing-method = \"polygon\"\nmultipack = true\nrotate = true\nstack-identical = true\nstack-flipped = true\nstack-rotated = true\n");

    const auto settings {pixelpack::LoadProject(file)};
    REQUIRE(settings.has_value());
    CHECK(settings->scale == 50);
    CHECK(settings->scaleMode == pixelpack::ScaleMode::lanczos);
    CHECK(settings->pack.method == pixelpack::PlacingMethod::polygon);
    CHECK(settings->pack.canMultipack);
    CHECK(settings->pack.canRotate);
    CHECK(settings->stack.shouldStackIdentical);
    CHECK(settings->stack.shouldStackFlipped);
    CHECK(settings->stack.shouldStackRotated);

    pixelpack::test::WriteText(file, "padding = 1\n");
    const auto defaults {pixelpack::LoadProject(file)};

    REQUIRE(defaults.has_value());
    CHECK(defaults->scale == 100);
    CHECK(defaults->pack.method == pixelpack::PlacingMethod::maxRects);
    CHECK_FALSE(defaults->pack.canMultipack);
    CHECK_FALSE(defaults->stack.shouldStackIdentical);

    pixelpack::test::WriteText(file, "scale = 0\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());

    pixelpack::test::WriteText(file, "scale = 150\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());

    pixelpack::test::WriteText(file, "scale-mode = \"sharp\"\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());

    pixelpack::test::WriteText(file, "placing-method = \"skyline\"\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());

    pixelpack::test::WriteText(file, "pack-mode = \"best\"\n");
    CHECK(pixelpack::LoadProject(file)->pack.mode == pixelpack::PackMode::best);

    pixelpack::test::WriteText(file, "pack-mode = \"perfect\"\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());

    pixelpack::test::WriteText(file, "heuristic = \"contact-point\"\n");
    CHECK(pixelpack::LoadProject(file)->pack.heuristic == pixelpack::Heuristic::contactPoint);

    pixelpack::test::WriteText(file, "heuristic = \"guess\"\n");
    CHECK_FALSE(pixelpack::LoadProject(file).has_value());
}

TEST_CASE("SaveProject and LoadProject round-trip the layout settings")
{
    const pixelpack::test::TempDir dir {"pixelpack-project-layout-roundtrip"};
    const auto file {dir.GetPath() / "hero.pixp"};
    pixelpack::ProjectSettings saved {};
    saved.pack.method = pixelpack::PlacingMethod::grid;
    saved.pack.mode = pixelpack::PackMode::fast;
    saved.pack.heuristic = pixelpack::Heuristic::bottomLeft;
    saved.pack.canMultipack = true;
    saved.pack.canRotate = true;
    saved.scale = 25;
    saved.scaleMode = pixelpack::ScaleMode::box;
    saved.stack = {.shouldStackIdentical = true, .shouldStackFlipped = false, .shouldStackRotated = true};

    REQUIRE(pixelpack::SaveProject(file, saved).has_value());
    
    const auto loaded {pixelpack::LoadProject(file)};
    REQUIRE(loaded.has_value());
    CHECK(loaded->pack.method == pixelpack::PlacingMethod::grid);
    CHECK(loaded->pack.mode == pixelpack::PackMode::fast);
    CHECK(loaded->pack.heuristic == pixelpack::Heuristic::bottomLeft);
    CHECK(loaded->pack.canMultipack);
    CHECK(loaded->pack.canRotate);
    CHECK(loaded->scale == 25);
    CHECK(loaded->scaleMode == pixelpack::ScaleMode::box);
    CHECK(loaded->stack.shouldStackIdentical);
    CHECK_FALSE(loaded->stack.shouldStackFlipped);
    CHECK(loaded->stack.shouldStackRotated);
}
