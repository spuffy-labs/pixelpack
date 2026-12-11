#include "core/pipeline/image_cache.hpp"
#include "core/pipeline/image_files.hpp"
#include "support/pipeline_fixtures.hpp"
#include <algorithm>
#include <stop_token>
#include <string>
#include <vector>

namespace
{
    using pixelpack::test::WriteSampleSprites;
    using pixelpack::test::WriteSprite;

    [[nodiscard]] std::vector<std::string> GetNames(const pixelpack::FolderScan &scan)
    {
        std::vector<std::string> names {};

        for (const auto &file : scan.files)
        {
            names.push_back(file.name);
        }

        std::ranges::sort(names);
        return names;
    }
}

TEST_CASE("ScanFolders lists the images of a folder and skips the output image in any texture format")
{
    const pixelpack::test::TempDir dir {"pixelpack-files-list"};
    WriteSampleSprites(dir.GetPath() / "in");
    WriteSprite(dir.GetPath() / "in" / "atlas.png", 4, 4, 5);
    WriteSprite(dir.GetPath() / "in" / "atlas.jpg", 4, 4, 5);

    const auto all {pixelpack::ScanFolders({dir.GetPath() / "in"})};
    const auto filtered {pixelpack::ScanFolders({dir.GetPath() / "in"}, dir.GetPath() / "in" / "atlas")};
    REQUIRE(all.size() == 1);
    REQUIRE(filtered.size() == 1);
    CHECK(GetNames(all[0]) == std::vector<std::string> {"a.png", "atlas.jpg", "atlas.png", "sub/b.PNG"});
    CHECK(GetNames(filtered[0]) == std::vector<std::string> {"a.png", "sub/b.PNG"});
}

TEST_CASE("ScanFolders records the size and the modification stamp of every image")
{
    const pixelpack::test::TempDir dir {"pixelpack-files-stamp"};
    WriteSprite(dir.GetPath() / "in" / "a.png", 8, 8, 10);

    const auto scans {pixelpack::ScanFolders({dir.GetPath() / "in"})};
    REQUIRE(scans[0].files.size() == 1);
    CHECK(scans[0].files[0].size == std::filesystem::file_size(dir.GetPath() / "in" / "a.png"));
    CHECK(scans[0].files[0].modified == std::filesystem::last_write_time(dir.GetPath() / "in" / "a.png").time_since_epoch().count());
}

TEST_CASE("ScanFolders names the images the same way with or without a trailing separator")
{
    const pixelpack::test::TempDir dir {"pixelpack-files-separator"};
    WriteSampleSprites(dir.GetPath() / "in");

    const auto plain {pixelpack::ScanFolders({dir.GetPath() / "in"})};
    const auto separated {pixelpack::ScanFolders({dir.GetPath() / "in" / ""})};
    CHECK(GetNames(separated[0]) == GetNames(plain[0]));
    CHECK(GetNames(plain[0]) == std::vector<std::string> {"a.png", "sub/b.PNG"});
}

TEST_CASE("ScanFolders reports an unreadable folder without hiding the others")
{
    const pixelpack::test::TempDir dir {"pixelpack-files-unreadable"};
    WriteSampleSprites(dir.GetPath() / "in");

    const auto scans {pixelpack::ScanFolders({dir.GetPath() / "missing", dir.GetPath() / "in"})};
    REQUIRE(scans.size() == 2);
    CHECK_FALSE(scans[0].error.empty());
    CHECK(scans[1].error.empty());
    CHECK(scans[1].files.size() == 2);
}

TEST_CASE("ScanFolders stops when asked to")
{
    const pixelpack::test::TempDir dir {"pixelpack-files-stop"};
    WriteSampleSprites(dir.GetPath() / "in");
    std::stop_source stop {};
    stop.request_stop();

    const auto scans {pixelpack::ScanFolders({dir.GetPath() / "in"}, {}, stop.get_token())};
    REQUIRE(scans.size() == 1);
    CHECK_FALSE(scans[0].error.empty());
}

TEST_CASE("FingerprintImages changes when the images change")
{
    const pixelpack::test::TempDir dir {"pixelpack-files-fingerprint"};
    WriteSampleSprites(dir.GetPath() / "in");

    const std::vector<std::filesystem::path> folders {dir.GetPath() / "in"};
    const auto before {pixelpack::FingerprintImages(pixelpack::ScanFolders(folders))};
    CHECK(before == pixelpack::FingerprintImages(pixelpack::ScanFolders(folders)));
    CHECK(pixelpack::FingerprintImages({}) == 0);

    WriteSprite(dir.GetPath() / "in" / "c.png", 4, 4, 30);
    const auto added {pixelpack::FingerprintImages(pixelpack::ScanFolders(folders))};
    CHECK(added != before);
    CHECK(pixelpack::FingerprintImages(pixelpack::ScanFolders(folders, dir.GetPath() / "in" / "c")) == before);

    WriteSprite(dir.GetPath() / "in" / "a.png", 16, 16, 10);
    CHECK(pixelpack::FingerprintImages(pixelpack::ScanFolders(folders)) != added);
}

TEST_CASE("FingerprintImages changes when a folder becomes unreadable")
{
    const pixelpack::test::TempDir dir {"pixelpack-files-fingerprint-folder"};
    WriteSampleSprites(dir.GetPath() / "in");

    const auto readable {pixelpack::FingerprintImages(pixelpack::ScanFolders({dir.GetPath() / "in"}))};
    const auto unreadable {pixelpack::FingerprintImages(pixelpack::ScanFolders({dir.GetPath() / "missing"}))};
    CHECK(readable != unreadable);
    CHECK(unreadable != 0);
}

TEST_CASE("MergeScans sorts the images of all the folders by name")
{
    const pixelpack::test::TempDir dir {"pixelpack-files-merge"};
    WriteSprite(dir.GetPath() / "first" / "b.png", 4, 4, 1);
    WriteSprite(dir.GetPath() / "second" / "a.png", 4, 4, 2);

    const auto files {pixelpack::MergeScans(pixelpack::ScanFolders({dir.GetPath() / "first", dir.GetPath() / "second"}))};
    REQUIRE(files.has_value());
    REQUIRE(files->size() == 2);
    CHECK((*files)[0].name == "a.png");
    CHECK((*files)[1].name == "b.png");
}

TEST_CASE("MergeScans reports duplicate names and unreadable folders")
{
    const pixelpack::test::TempDir dir {"pixelpack-files-merge-errors"};
    WriteSprite(dir.GetPath() / "first" / "a.png", 4, 4, 1);
    WriteSprite(dir.GetPath() / "second" / "a.png", 4, 4, 2);

    const auto duplicate {pixelpack::MergeScans(pixelpack::ScanFolders({dir.GetPath() / "first", dir.GetPath() / "second"}))};
    const auto unreadable {pixelpack::MergeScans(pixelpack::ScanFolders({dir.GetPath() / "first", dir.GetPath() / "missing"}))};
    REQUIRE_FALSE(duplicate.has_value());
    CHECK(duplicate.error().find("a.png") != std::string::npos);
    CHECK_FALSE(unreadable.has_value());
}

TEST_CASE("ImageCache serves an unchanged image from memory")
{
    const pixelpack::test::TempDir dir {"pixelpack-cache-hit"};
    WriteSprite(dir.GetPath() / "in" / "a.png", 8, 8, 10);
    const auto file {pixelpack::ScanFolders({dir.GetPath() / "in"})[0].files[0]};
    pixelpack::ImageCache cache {pixelpack::kImageCacheBudget};

    const auto first {cache.Read(file)};
    std::filesystem::remove(file.path);
    const auto second {cache.Read(file)};
    REQUIRE(first.has_value());
    REQUIRE(second.has_value());
    CHECK(second->w == 8);
    CHECK(second->pixels == first->pixels);
}

TEST_CASE("ImageCache reads the image again when its size or its stamp changes")
{
    const pixelpack::test::TempDir dir {"pixelpack-cache-stale"};
    WriteSprite(dir.GetPath() / "in" / "a.png", 8, 8, 10);
    const auto file {pixelpack::ScanFolders({dir.GetPath() / "in"})[0].files[0]};
    pixelpack::ImageCache cache {pixelpack::kImageCacheBudget};

    REQUIRE(cache.Read(file).has_value());
    std::filesystem::remove(file.path);

    auto resized {file};
    resized.size += 1;
    auto touched {file};
    touched.modified += 1;
    CHECK_FALSE(cache.Read(resized).has_value());
    CHECK_FALSE(cache.Read(touched).has_value());
}

TEST_CASE("ImageCache does not keep images over its budget")
{
    const pixelpack::test::TempDir dir {"pixelpack-cache-budget"};
    WriteSprite(dir.GetPath() / "in" / "a.png", 8, 8, 10);
    const auto file {pixelpack::ScanFolders({dir.GetPath() / "in"})[0].files[0]};
    pixelpack::ImageCache cache {0};

    REQUIRE(cache.Read(file).has_value());
    std::filesystem::remove(file.path);
    CHECK_FALSE(cache.Read(file).has_value());
}

TEST_CASE("ImageCache prunes the images that were not read since the last prune")
{
    const pixelpack::test::TempDir dir {"pixelpack-cache-prune"};
    WriteSprite(dir.GetPath() / "in" / "a.png", 8, 8, 10);
    const auto file {pixelpack::ScanFolders({dir.GetPath() / "in"})[0].files[0]};
    pixelpack::ImageCache cache {pixelpack::kImageCacheBudget};

    REQUIRE(cache.Read(file).has_value());
    cache.Prune();
    std::filesystem::remove(file.path);

    CHECK(cache.Read(file).has_value());
    cache.Prune();
    cache.Prune();
    CHECK_FALSE(cache.Read(file).has_value());
}
