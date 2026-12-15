#include "core/project/settings.hpp"
#include "support/test_helpers.hpp"
#include <doctest/doctest.h>
#include <filesystem>
#include <set>
#include <string>
#include <string_view>

namespace
{
    using pixelpack::ProjectSettings;
    using pixelpack::Setting;
    using pixelpack::test::ReadText;
    using pixelpack::test::TempDir;

    [[nodiscard]] const Setting &GetSetting(const std::string_view key)
    {
        const auto *const setting {pixelpack::FindSetting(key)};
        REQUIRE(setting != nullptr);
        return *setting;
    }

    [[nodiscard]] ProjectSettings MakeCustomSettings()
    {
        ProjectSettings settings {};
        settings.scale = 50;
        settings.extrude = 3;
        settings.pack = {.maxW = 1000, .maxH = 500, .fixedW = 64, .fixedH = 32, .padding = 2, .borderPadding = 4, .shouldForceSquare = true, .canMultipack = true, .canRotate = true, .constraint = pixelpack::SizeConstraint::powerOfTwo, .method = pixelpack::PlacingMethod::grid, .mode = pixelpack::PackMode::best, .heuristic = pixelpack::Heuristic::contactPoint};
        settings.texture = {.compression = 75, .format = pixelpack::TextureFormat::jpeg, .pixel = pixelpack::PixelFormat::rgb565, .transparency = pixelpack::Transparency::premultiply};
        settings.scaleMode = pixelpack::ScaleMode::lanczos;
        settings.stack = {.shouldStackIdentical = true, .shouldStackFlipped = true, .shouldStackRotated = true};
        settings.trim = {.margin = 5, .threshold = 20, .mode = pixelpack::TrimMode::flushPosition};
        settings.layout = pixelpack::JsonLayout::hash;
        settings.dataFormat = pixelpack::DataFormat::spine;
        settings.disabledMode = pixelpack::DisabledMode::remove;
        return settings;
    }
}

TEST_CASE("Every setting has a unique key, a help text and valid operations")
{
    std::set<std::string_view> keys {};

    for (const auto &setting : pixelpack::GetSettings())
    {
        CAPTURE(setting.key);
        CHECK(keys.insert(setting.key).second);
        CHECK_FALSE(setting.help.empty());
        CHECK(setting.min <= setting.max);
        CHECK(setting.assign != nullptr);
        CHECK(setting.read != nullptr);
        CHECK(setting.isSaved != nullptr);
    }
}

TEST_CASE("FindSetting finds a setting by its key")
{
    const auto *const found {pixelpack::FindSetting("scale")};
    REQUIRE(found != nullptr);
    CHECK(found->key == "scale");
    CHECK(pixelpack::FindSetting("not-a-setting") == nullptr);
}

TEST_CASE("ApplySetting rejects numbers outside the range")
{
    ProjectSettings settings {};
    const auto &scale {GetSetting("scale")};

    const auto tooBig {pixelpack::ApplySetting(scale, settings, 101)};
    REQUIRE_FALSE(tooBig.has_value());
    CHECK(tooBig.error() == "'scale' must be between 1 and 100");

    const auto tooSmall {pixelpack::ApplySetting(GetSetting("max-size"), settings, 0)};
    REQUIRE_FALSE(tooSmall.has_value());
    CHECK(tooSmall.error() == "'max-size' must be at least 1");

    CHECK(pixelpack::ApplySetting(scale, settings, 50).has_value());
    CHECK(settings.scale == 50);
}

TEST_CASE("ApplySetting rejects unknown names")
{
    ProjectSettings settings {};
    const auto result {pixelpack::ApplySetting(GetSetting("format"), settings, std::string {"xyz"})};

    REQUIRE_FALSE(result.has_value());
    CHECK(result.error().contains("xyz"));
    CHECK(settings.layout == pixelpack::JsonLayout::array);
}

TEST_CASE("The maximum size sets both sides and the width and height override it")
{
    ProjectSettings settings {};

    REQUIRE(pixelpack::ApplySetting(GetSetting("max-size"), settings, 100).has_value());
    CHECK(settings.pack.maxW == 100);
    CHECK(settings.pack.maxH == 100);

    REQUIRE(pixelpack::ApplySetting(GetSetting("max-width"), settings, 50).has_value());
    CHECK(settings.pack.maxW == 50);
    CHECK(settings.pack.maxH == 100);
}

TEST_CASE("Changing the texture format adapts the pixel format and the compression")
{
    ProjectSettings settings {};

    REQUIRE(pixelpack::ApplySetting(GetSetting("texture-format"), settings, std::string {"jpeg"}).has_value());
    CHECK(settings.texture.format == pixelpack::TextureFormat::jpeg);
    CHECK(settings.texture.compression == pixelpack::FindCompressionRange(pixelpack::TextureFormat::jpeg)->defaultValue);
    CHECK(pixelpack::ValidateTexture(settings.texture).has_value());
}

TEST_CASE("Every setting survives saving and loading")
{
    const TempDir dir {"pixelpack-settings-roundtrip"};
    const auto file {dir.GetPath() / "hero.pixp"};
    const auto original {MakeCustomSettings()};

    REQUIRE(pixelpack::SaveProject(file, original).has_value());

    const auto loaded {pixelpack::LoadProject(file)};
    REQUIRE(loaded.has_value());

    for (const auto &setting : pixelpack::GetSettings())
    {
        CAPTURE(setting.key);
        CHECK(setting.read(original) != setting.read(ProjectSettings {}));
        CHECK(setting.read(*loaded) == setting.read(original));
    }
}

TEST_CASE("The limits are saved as one maximum size only when both sides match")
{
    const TempDir dir {"pixelpack-settings-limits"};
    const auto file {dir.GetPath() / "hero.pixp"};
    ProjectSettings settings {};

    REQUIRE(pixelpack::SaveProject(file, settings).has_value());
    CHECK(ReadText(file).contains("max-size = 4096"));
    CHECK_FALSE(ReadText(file).contains("max-width"));

    settings.pack.maxH = 512;

    REQUIRE(pixelpack::SaveProject(file, settings).has_value());
    CHECK(ReadText(file).contains("max-width = 4096"));
    CHECK(ReadText(file).contains("max-height = 512"));
    CHECK_FALSE(ReadText(file).contains("max-size"));
}

TEST_CASE("Optional settings are saved only when they have an effect")
{
    const TempDir dir {"pixelpack-settings-optional"};
    const auto file {dir.GetPath() / "hero.pixp"};
    ProjectSettings settings {};
    settings.texture = pixelpack::ChangeTextureFormat(settings.texture, pixelpack::TextureFormat::bmp);

    REQUIRE(pixelpack::SaveProject(file, settings).has_value());
    CHECK_FALSE(ReadText(file).contains("compression"));
    CHECK_FALSE(ReadText(file).contains("fixed-width"));
    CHECK_FALSE(ReadText(file).contains("fixed-height"));

    settings.pack.fixedW = 64;

    REQUIRE(pixelpack::SaveProject(file, settings).has_value());
    CHECK(ReadText(file).contains("fixed-width = 64"));
    CHECK_FALSE(ReadText(file).contains("fixed-height"));
}

TEST_CASE("Every setting is documented in the command-line guide")
{
    const auto guide {ReadText(std::filesystem::path {PIXELPACK_TEST_DOCS_DIR} / "cli.md")};
    REQUIRE_FALSE(guide.empty());

    for (const auto &setting : pixelpack::GetSettings())
    {
        CAPTURE(setting.key);
        CHECK(guide.contains("`--" + std::string {setting.key} + "`"));
    }
}
