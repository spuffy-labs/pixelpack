#pragma once

#include "core/image/image.hpp"
#include "core/option.hpp"
#include <array>
#include <expected>
#include <string>
#include <string_view>

namespace pixelpack
{
    enum class ScaleMode
    {
        nearest,
        box,
        bilinear,
        bicubic,
        mitchell,
        lanczos
    };

    inline constexpr auto kMinScale {1};
    inline constexpr auto kMaxScale {100};

    inline constexpr std::array kScaleModes
    {
        Option<ScaleMode> {ScaleMode::nearest, "nearest", "Fast (nearest)", "Keeps hard pixel edges; best for pixel art"},
        Option<ScaleMode> {ScaleMode::box, "box", "Box (area average)", "Averages the covered pixels; clean and slightly soft"},
        Option<ScaleMode> {ScaleMode::bilinear, "bilinear", "Smooth (bilinear)", "Soft result without ringing"},
        Option<ScaleMode> {ScaleMode::bicubic, "bicubic", "Bicubic (Catmull-Rom)", "Sharper than bilinear, may ring slightly"},
        Option<ScaleMode> {ScaleMode::mitchell, "mitchell", "Mitchell", "Balanced between sharp and soft"},
        Option<ScaleMode> {ScaleMode::lanczos, "lanczos", "Lanczos", "Sharpest, may ring around high-contrast edges"}
    };

    [[nodiscard]] int ComputeScaledLength(const int length, const int percent, const double factor = 1.0) noexcept;
    [[nodiscard]] Image ScaleImage(const Image &image, const int percent, const ScaleMode mode, const double factor = 1.0);
    [[nodiscard]] std::string_view GetScaleModeName(const ScaleMode mode) noexcept;
    [[nodiscard]] std::expected<ScaleMode, std::string> ParseScaleMode(const std::string_view name);
}
