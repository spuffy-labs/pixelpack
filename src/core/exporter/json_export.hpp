#pragma once

#include "core/image/sprite.hpp"
#include "core/image/trim.hpp"
#include "core/option.hpp"
#include "core/packing/packer.hpp"
#include "core/packing/stacking.hpp"
#include <array>
#include <cstddef>
#include <expected>
#include <span>
#include <string>
#include <string_view>

namespace pixelpack
{
    enum class JsonLayout
    {
        array,
        hash
    };

    inline constexpr std::array kJsonLayouts
    {
        Option<JsonLayout> {JsonLayout::array, "array", "array", "The frames are a list, each with its file name"},
        Option<JsonLayout> {JsonLayout::hash, "hash", "hash", "The frames are an object keyed by file name"}
    };

    struct SheetExport
    {
        std::size_t sheet {0};
        int scalePercent {100};
        bool isStrict {false};
        std::span<const Sprite> sprites {};
        std::span<const SpriteLink> links {};
        const PackResult &layout;
        std::string_view imageName {};
        std::string_view pixelFormat {};
        TrimMode trim {TrimMode::none};
        JsonLayout jsonLayout {JsonLayout::array};
    };

    [[nodiscard]] std::string ExportJson(const SheetExport &input);
    [[nodiscard]] std::string_view GetJsonLayoutName(const JsonLayout layout) noexcept;
    [[nodiscard]] std::expected<JsonLayout, std::string> ParseJsonLayout(const std::string_view name);
}
