#pragma once

#include "core/exporter/data_format.hpp"
#include "core/geometry.hpp"
#include "core/image/image.hpp"
#include "core/image/sprite.hpp"
#include "core/packing/packer.hpp"
#include "core/packing/stacking.hpp"
#include "core/pipeline/image_cache.hpp"
#include "core/pipeline/image_files.hpp"
#include "core/project/project.hpp"
#include "core/texture/texture.hpp"
#include <cstddef>
#include <expected>
#include <filesystem>
#include <functional>
#include <optional>
#include <stop_token>
#include <string>
#include <vector>

namespace pixelpack
{
    inline constexpr auto kPlaceholderBorder {1};

    using WriteProgress = std::function<void(const std::size_t done, const std::size_t total, const std::string &step)>;

    struct BuiltAtlas
    {
        std::size_t disabledCount {0};
        PackResult layout {};
        std::vector<Image> images {};
        std::vector<Sprite> sprites {};
        std::vector<SpriteLink> links {};
    };

    struct PackReport
    {
        std::size_t spriteCount {0};
        std::size_t stackedCount {0};
        std::size_t disabledCount {0};
        std::vector<Size> sheets {};
        std::vector<std::filesystem::path> imagePaths {};
        std::vector<std::filesystem::path> dataPaths {};
    };

    [[nodiscard]] std::size_t CountEnabledSprites(const BuiltAtlas &built);
    [[nodiscard]] std::filesystem::path MakeImagePath(const std::filesystem::path &output, const TextureFormat format, const std::optional<std::size_t> sheet = {});
    [[nodiscard]] std::filesystem::path MakeDataPath(const std::filesystem::path &output, const DataFormat format, const std::optional<std::size_t> sheet = {});
    [[nodiscard]] std::expected<BuiltAtlas, std::string> BuildAtlas(const ProjectSettings &settings, const std::stop_token stop = {});
    [[nodiscard]] std::expected<BuiltAtlas, std::string> BuildAtlas(const ProjectSettings &settings, const std::vector<FolderScan> &scans, ImageCache &cache, const std::stop_token stop = {});
    [[nodiscard]] std::expected<PackReport, std::string> WriteAtlas(const BuiltAtlas &built, const ProjectSettings &settings, const WriteProgress &progress = {});
    [[nodiscard]] std::expected<PackReport, std::string> RunPack(const ProjectSettings &settings);
}
