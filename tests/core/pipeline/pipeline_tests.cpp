#include "core/pipeline/pipeline.hpp"
#include "core/pipeline/image_files.hpp"
#include "support/pipeline_fixtures.hpp"
#include <nlohmann/json.hpp>

namespace
{
    using pixelpack::test::MakeProjectSettings;

    using pixelpack::test::WriteSampleSprites;

    using pixelpack::test::WriteSprite;
}

TEST_CASE("RunPack writes an atlas and its JSON")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-basic"};
    WriteSampleSprites(dir.GetPath() / "in");

    const auto report {pixelpack::RunPack(MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "out" / "atlas"))};

    REQUIRE(report.has_value());
    CHECK(report->spriteCount == 2);

    const auto atlas {pixelpack::ReadImage(report->imagePaths[0])};
    REQUIRE(atlas.has_value());
    CHECK(atlas->w == report->sheets[0].w);
    CHECK(atlas->h == report->sheets[0].h);

    const auto json = nlohmann::json::parse(pixelpack::test::ReadText(report->dataPaths[0]));
    REQUIRE(json["frames"].size() == 2);
    CHECK(json["frames"][0]["filename"] == "a.png");
    CHECK(json["frames"][1]["filename"] == "sub/b.PNG");
    CHECK(json["meta"]["image"] == "atlas.png");
}

TEST_CASE("RunPack supports the hash layout")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-hash"};
    WriteSampleSprites(dir.GetPath() / "in");
    auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "atlas")};
    settings.layout = pixelpack::JsonLayout::hash;

    const auto report {pixelpack::RunPack(settings)};

    REQUIRE(report.has_value());
    const auto json = nlohmann::json::parse(pixelpack::test::ReadText(report->dataPaths[0]));
    CHECK(json["frames"].contains("a.png"));
    CHECK(json["frames"].contains("sub/b.PNG"));
}

TEST_CASE("RunPack writes non-ASCII sprite and image names as UTF-8")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-utf8"};
    WriteSprite(dir.GetPath() / "in" / std::filesystem::path {u8"città"} / std::filesystem::path {u8"perché.png"}, 4, 4, 10);

    const auto report {pixelpack::RunPack(MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / std::filesystem::path {u8"atlante-ü"}))};

    REQUIRE(report.has_value());
    const auto json = nlohmann::json::parse(pixelpack::test::ReadText(report->dataPaths[0]));
    CHECK(json["frames"][0]["filename"] == "città/perché.png");
    CHECK(json["meta"]["image"] == "atlante-ü.png");
}

TEST_CASE("RunPack is deterministic")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-deterministic"};
    WriteSampleSprites(dir.GetPath() / "in");

    const auto first {pixelpack::RunPack(MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "first"))};
    const auto second {pixelpack::RunPack(MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "second"))};

    REQUIRE(first.has_value());
    REQUIRE(second.has_value());
    CHECK(pixelpack::test::ReadText(first->imagePaths[0]) == pixelpack::test::ReadText(second->imagePaths[0]));

    const auto firstJson = nlohmann::json::parse(pixelpack::test::ReadText(first->dataPaths[0]));
    const auto secondJson = nlohmann::json::parse(pixelpack::test::ReadText(second->dataPaths[0]));
    CHECK(firstJson["frames"] == secondJson["frames"]);
}

TEST_CASE("RunPack ignores its own previous output")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-rerun"};
    WriteSampleSprites(dir.GetPath() / "in");
    const auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "in" / "atlas")};

    const auto first {pixelpack::RunPack(settings)};
    const auto second {pixelpack::RunPack(settings)};

    REQUIRE(first.has_value());
    REQUIRE(second.has_value());
    CHECK(second->spriteCount == 2);
}

TEST_CASE("RunPack reports invalid input")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-errors"};
    std::filesystem::create_directories(dir.GetPath() / "empty");
    WriteSampleSprites(dir.GetPath() / "in");

    CHECK_FALSE(pixelpack::RunPack(MakeProjectSettings({}, dir.GetPath() / "atlas")).has_value());
    CHECK_FALSE(pixelpack::RunPack(MakeProjectSettings(dir.GetPath() / "in", {})).has_value());
    CHECK_FALSE(pixelpack::RunPack(MakeProjectSettings(dir.GetPath() / "missing", dir.GetPath() / "atlas")).has_value());
    CHECK_FALSE(pixelpack::RunPack(MakeProjectSettings(dir.GetPath() / "empty", dir.GetPath() / "atlas")).has_value());
}

TEST_CASE("RunPack reports sprites that do not fit")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-too-big"};
    WriteSampleSprites(dir.GetPath() / "in");
    auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "atlas")};
    settings.pack.maxW = 4;
    settings.pack.maxH = 4;

    CHECK_FALSE(pixelpack::RunPack(settings).has_value());
}

TEST_CASE("BuildAtlas packs in memory without writing files")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-build"};
    WriteSampleSprites(dir.GetPath() / "in");

    const auto built {pixelpack::BuildAtlas({.smartFolders = {dir.GetPath() / "in"}})};

    REQUIRE(built.has_value());
    CHECK(built->sprites.size() == 2);
    CHECK(built->images[0].w == built->layout.sheets[0].w);
    CHECK(built->images[0].h == built->layout.sheets[0].h);
    CHECK_FALSE(std::filesystem::exists(dir.GetPath() / "atlas.png"));
}

TEST_CASE("WriteAtlas writes a previously built atlas")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-write"};
    WriteSampleSprites(dir.GetPath() / "in");
    const auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "out" / "atlas")};
    const auto built {pixelpack::BuildAtlas(settings)};
    REQUIRE(built.has_value());

    const auto report {pixelpack::WriteAtlas(*built, settings)};

    REQUIRE(report.has_value());
    CHECK(std::filesystem::exists(report->imagePaths[0]));
    CHECK(std::filesystem::exists(report->dataPaths[0]));
    CHECK_FALSE(pixelpack::WriteAtlas(*built, MakeProjectSettings(dir.GetPath() / "in", {})).has_value());
}

TEST_CASE("BuildAtlas merges several smart folders")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-folders"};
    WriteSampleSprites(dir.GetPath() / "first");
    WriteSprite(dir.GetPath() / "second" / "c.png", 4, 4, 30);
    pixelpack::ProjectSettings settings {.smartFolders = {dir.GetPath() / "second", dir.GetPath() / "first"}};

    const auto built {pixelpack::BuildAtlas(settings)};

    REQUIRE(built.has_value());
    REQUIRE(built->sprites.size() == 3);
    CHECK(built->sprites[0].name == "a.png");
    CHECK(built->sprites[1].name == "c.png");
    CHECK(built->sprites[2].name == "sub/b.PNG");
}

TEST_CASE("BuildAtlas reports sprites with the same name in different smart folders")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-duplicates"};
    WriteSprite(dir.GetPath() / "first" / "a.png", 4, 4, 1);
    WriteSprite(dir.GetPath() / "second" / "a.png", 4, 4, 2);

    const auto built {pixelpack::BuildAtlas({.smartFolders = {dir.GetPath() / "first", dir.GetPath() / "second"}})};

    REQUIRE_FALSE(built.has_value());
    CHECK(built.error().find("a.png") != std::string::npos);
}

TEST_CASE("ListImageNames lists the images of a folder and skips the output image in any texture format")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-list"};
    WriteSampleSprites(dir.GetPath() / "in");
    WriteSprite(dir.GetPath() / "in" / "atlas.png", 4, 4, 5);
    WriteSprite(dir.GetPath() / "in" / "atlas.jpg", 4, 4, 5);

    const auto all {pixelpack::ListImageNames(dir.GetPath() / "in")};
    const auto filtered {pixelpack::ListImageNames(dir.GetPath() / "in", dir.GetPath() / "in" / "atlas")};

    REQUIRE(all.has_value());
    REQUIRE(filtered.has_value());
    CHECK(*all == std::vector<std::string> {"a.png", "atlas.jpg", "atlas.png", "sub/b.PNG"});
    CHECK(*filtered == std::vector<std::string> {"a.png", "sub/b.PNG"});
    CHECK_FALSE(pixelpack::ListImageNames(dir.GetPath() / "missing").has_value());
}

TEST_CASE("FingerprintImages changes when the images change")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-fingerprint"};
    WriteSampleSprites(dir.GetPath() / "in");

    const std::vector<std::filesystem::path> folders {dir.GetPath() / "in"};
    const auto before {pixelpack::FingerprintImages(folders)};

    CHECK(before == pixelpack::FingerprintImages(folders));
    CHECK(pixelpack::FingerprintImages({}) == 0);

    WriteSprite(dir.GetPath() / "in" / "c.png", 4, 4, 30);
    const auto added {pixelpack::FingerprintImages(folders)};

    CHECK(added != before);
    CHECK(pixelpack::FingerprintImages(folders, dir.GetPath() / "in" / "c") == before);

    WriteSprite(dir.GetPath() / "in" / "a.png", 16, 16, 10);

    CHECK(pixelpack::FingerprintImages(folders) != added);
}

TEST_CASE("RunPack writes the texture in the chosen format")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-texture"};
    WriteSampleSprites(dir.GetPath() / "in");
    auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "in" / "atlas")};
    settings.texture = pixelpack::ChangeTextureFormat(settings.texture, pixelpack::TextureFormat::jpeg);

    const auto report {pixelpack::RunPack(settings)};

    REQUIRE(report.has_value());
    CHECK(report->imagePaths[0] == dir.GetPath() / "in" / "atlas.jpg");
    CHECK(std::filesystem::exists(report->imagePaths[0]));
    CHECK(settings.texture.pixel == pixelpack::PixelFormat::rgb888);

    const auto json = nlohmann::json::parse(pixelpack::test::ReadText(report->dataPaths[0]));
    CHECK(json["meta"]["image"] == "atlas.jpg");
    CHECK(json["meta"]["format"] == "RGB888");

    settings.texture = pixelpack::ChangeTextureFormat(settings.texture, pixelpack::TextureFormat::png);
    const auto again {pixelpack::RunPack(settings)};

    REQUIRE(again.has_value());
    CHECK(again->spriteCount == 2);
}

TEST_CASE("BuildAtlas applies the pixel format and transparency to the atlas")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-pixels"};
    WriteSampleSprites(dir.GetPath() / "in");
    pixelpack::ProjectSettings settings {.smartFolders = {dir.GetPath() / "in"}};
    settings.texture.pixel = pixelpack::PixelFormat::gray;

    const auto built {pixelpack::BuildAtlas(settings)};

    REQUIRE(built.has_value());
    CHECK(built->images[0].pixels[0] == built->images[0].pixels[1]);
    CHECK(built->images[0].pixels[3] == 255);
}

TEST_CASE("BuildAtlas rejects an invalid texture combination")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-invalid-texture"};
    WriteSampleSprites(dir.GetPath() / "in");
    pixelpack::ProjectSettings settings {.smartFolders = {dir.GetPath() / "in"}};
    settings.texture.format = pixelpack::TextureFormat::jpeg;

    CHECK_FALSE(pixelpack::BuildAtlas(settings).has_value());
}

TEST_CASE("RunPack with multipack writes numbered sheets and skips them as sprites")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-multipack"};
    WriteSprite(dir.GetPath() / "in" / "a.png", 8, 8, 10);
    WriteSprite(dir.GetPath() / "in" / "b.png", 8, 8, 20);
    WriteSprite(dir.GetPath() / "in" / "c.png", 8, 8, 30);
    auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "in" / "atlas")};
    settings.pack.maxW = 8;
    settings.pack.maxH = 8;

    CHECK_FALSE(pixelpack::RunPack(settings).has_value());

    settings.pack.canMultipack = true;
    const auto report {pixelpack::RunPack(settings)};

    REQUIRE(report.has_value());
    REQUIRE(report->imagePaths.size() == 3);
    CHECK(report->imagePaths[2] == dir.GetPath() / "in" / "atlas-2.png");
    CHECK(std::filesystem::exists(dir.GetPath() / "in" / "atlas-2.json"));

    const auto json = nlohmann::json::parse(pixelpack::test::ReadText(report->dataPaths[1]));

    REQUIRE(json["frames"].size() == 1);
    CHECK(json["meta"]["image"] == "atlas-1.png");

    const auto again {pixelpack::RunPack(settings)};

    REQUIRE(again.has_value());
    CHECK(again->spriteCount == 3);
    CHECK(pixelpack::ListImageNames(dir.GetPath() / "in", dir.GetPath() / "in" / "atlas")->size() == 3);
}

TEST_CASE("RunPack with the polygon method exports a mesh")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-polygon"};
    WriteSampleSprites(dir.GetPath() / "in");
    auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "atlas")};
    settings.pack.method = pixelpack::PlacingMethod::polygon;

    const auto report {pixelpack::RunPack(settings)};

    REQUIRE(report.has_value());

    const auto json = nlohmann::json::parse(pixelpack::test::ReadText(report->dataPaths[0]));

    CHECK(json["frames"][0]["vertices"].size() == 4);
    CHECK(json["frames"][0]["verticesUV"].size() == 4);
    CHECK(json["frames"][0]["triangles"].size() == 2);
}

TEST_CASE("RunPack with rotation reports rotated frames")
{
    const pixelpack::test::TempDir dir {"pixelpack-pipeline-rotate"};
    WriteSprite(dir.GetPath() / "in" / "tall.png", 2, 10, 10);
    WriteSprite(dir.GetPath() / "in" / "wide.png", 10, 2, 20);
    auto settings {MakeProjectSettings(dir.GetPath() / "in", dir.GetPath() / "atlas")};
    settings.pack.maxW = 10;
    settings.pack.maxH = 10;

    CHECK_FALSE(pixelpack::RunPack(settings).has_value());

    settings.pack.canRotate = true;
    const auto report {pixelpack::RunPack(settings)};

    REQUIRE(report.has_value());

    const auto json = nlohmann::json::parse(pixelpack::test::ReadText(report->dataPaths[0]));
    const auto isRotated {json["frames"][0]["rotated"].get<bool>() || json["frames"][1]["rotated"].get<bool>()};

    CHECK(isRotated);
}
