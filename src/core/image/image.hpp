#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace pixelpack
{
    inline constexpr auto kChannelCount {4};
    inline constexpr auto kColorChannelCount {3};
    inline constexpr auto kAlphaChannel {3};

    struct Image
    {
        int w {0};
        int h {0};
        std::vector<std::uint8_t> pixels {};
    };

    [[nodiscard]] std::expected<Image, std::string> DecodeImage(const std::span<const std::uint8_t> bytes);
    [[nodiscard]] std::expected<Image, std::string> ReadImage(const std::filesystem::path &path);

    [[nodiscard]] constexpr std::size_t ComputePixelOffset(const int w, const int x, const int y) noexcept
    {
        const auto row {static_cast<std::size_t>(y)};
        const auto column {static_cast<std::size_t>(x)};
        return (row * static_cast<std::size_t>(w) + column) * kChannelCount;
    }
}
