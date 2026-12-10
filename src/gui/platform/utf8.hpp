#pragma once

#include <filesystem>
#include <string>

namespace pixelpack::gui
{
    [[nodiscard]] inline std::string ConvertToUtf8(const std::filesystem::path &path)
    {
        const auto text {path.u8string()};
        return std::string(reinterpret_cast<const char *>(text.data()), text.size());
    }

    [[nodiscard]] inline std::filesystem::path ConvertFromUtf8(const std::string &text)
    {
        return std::filesystem::path {reinterpret_cast<const char8_t *>(text.c_str())};
    }
}
