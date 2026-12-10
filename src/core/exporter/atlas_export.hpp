#pragma once

#include "core/image/sprite.hpp"
#include "core/image/trim.hpp"
#include "core/packing/packer.hpp"
#include "core/texture/texture.hpp"
#include <cstddef>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace pixelpack
{
    struct AtlasExport
    {
        bool isPremultiplied {false};
        std::span<const Sprite> sprites {};
        const PackResult &layout;
        std::span<const std::string> imageNames {};
        std::string_view dataName {};
        TrimMode trim {TrimMode::none};
        PixelFormat pixel {PixelFormat::rgba8888};
    };

    struct ResourceFile
    {
        std::filesystem::path path {};
        std::string text {};
    };

    [[nodiscard]] std::string ExportSparrowXml(const AtlasExport &input, const std::size_t sheet);
    [[nodiscard]] std::string ExportCocosPlist(const AtlasExport &input, const std::size_t sheet);
    [[nodiscard]] std::string ExportSpineAtlas(const AtlasExport &input);
    [[nodiscard]] std::vector<ResourceFile> ExportGodotResources(const AtlasExport &input);
}
