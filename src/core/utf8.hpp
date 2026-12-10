#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace pixelpack
{
    [[nodiscard]] inline std::string ConvertToUtf8(const std::filesystem::path &path)
    {
        const auto text {path.u8string()};
        return std::string(reinterpret_cast<const char *>(text.data()), text.size());
    }

    [[nodiscard]] inline std::string ConvertToGenericUtf8(const std::filesystem::path &path)
    {
        const auto text {path.generic_u8string()};
        return std::string(reinterpret_cast<const char *>(text.data()), text.size());
    }

    [[nodiscard]] inline std::filesystem::path ConvertFromUtf8(const std::string_view text)
    {
        return std::filesystem::path {std::u8string_view {reinterpret_cast<const char8_t *>(text.data()), text.size()}};
    }
}
