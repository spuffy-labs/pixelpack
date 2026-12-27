#pragma once

#include <expected>
#include <string>
#include <string_view>

namespace pixelpack
{
    [[nodiscard]] bool IsNewerVersion(const std::string_view candidate, const std::string_view current) noexcept;
    [[nodiscard]] std::string_view GetVersion() noexcept;
    [[nodiscard]] std::expected<std::string, std::string> ParseReleaseVersion(const std::string_view json);
}