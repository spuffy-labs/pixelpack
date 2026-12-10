#pragma once

#include "core/geometry.hpp"
#include "core/image/image.hpp"
#include "core/option.hpp"
#include <array>
#include <expected>
#include <string>
#include <string_view>

namespace pixelpack
{
    enum class TrimMode
    {
        none,
        trim,
        keepPosition,
        flushPosition,
        polygon
    };

    inline constexpr auto kMinTrimMargin {0};
    inline constexpr auto kDefaultTrimMargin {1};
    inline constexpr auto kMaxTrimMargin {64};
    inline constexpr auto kMinThreshold {1};
    inline constexpr auto kMaxThreshold {255};
    inline constexpr auto kMaxExtrude {64};

    inline constexpr std::array kTrimModes
    {
        Option<TrimMode> {TrimMode::none, "none", "None", "Sprites are stored whole"},
        Option<TrimMode> {TrimMode::trim, "trim", "Trim", "Removes the transparent border; the data keeps the original size and the offset, so sprites draw unchanged"},
        Option<TrimMode> {TrimMode::keepPosition, "trim-keep-position", "Trim (keep position)", "Removes the transparent border; the sprite size is the trimmed size and the data keeps where the trimmed area was"},
        Option<TrimMode> {TrimMode::flushPosition, "trim-flush-position", "Trim (flush position)", "Removes the transparent border; the trimmed image becomes the whole sprite, with no trace of the original size or position"},
        Option<TrimMode> {TrimMode::polygon, "polygon", "Polygon outline", "Trims the sprite and exports its outline as a mesh, so engines can skip the transparent pixels"}
    };

    struct TrimSettings
    {
        int margin {kDefaultTrimMargin};
        int threshold {kMinThreshold};
        TrimMode mode {TrimMode::none};
    };

    struct Trimmed
    {
        Image image {};
        Point offset {};
    };

    [[nodiscard]] Trimmed TrimImage(const Image &image, const int margin, const int threshold);
    [[nodiscard]] std::string_view GetTrimModeName(const TrimMode mode) noexcept;
    [[nodiscard]] std::expected<TrimMode, std::string> ParseTrimMode(const std::string_view name);
    [[nodiscard]] std::expected<void, std::string> ValidateTrim(const TrimSettings &settings);
}
