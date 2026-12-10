#pragma once

#include <cstdint>
#include <span>

namespace pixelpack::gui::assets
{
    [[nodiscard]] std::span<const std::uint8_t> GetPaperTexture() noexcept;
    [[nodiscard]] std::span<const std::uint8_t> GetBodyFont() noexcept;
    [[nodiscard]] std::span<const std::uint8_t> GetStrongFont() noexcept;
    [[nodiscard]] std::span<const std::uint8_t> GetHeavyFont() noexcept;
    [[nodiscard]] std::span<const std::uint8_t> GetWordmarkFont() noexcept;
    [[nodiscard]] std::span<const std::uint8_t> GetWindowIcon32() noexcept;
    [[nodiscard]] std::span<const std::uint8_t> GetWindowIcon64() noexcept;
    [[nodiscard]] std::span<const std::uint8_t> GetWindowIcon256() noexcept;
}
