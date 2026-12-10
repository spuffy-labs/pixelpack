#pragma once

#include "core/image/image.hpp"
#include "core/image/sprite.hpp"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace pixelpack::test
{
    class TempDir
    {
    public:

        explicit TempDir(const std::string &name)
            : path {std::filesystem::temp_directory_path() / name}
        {
            std::filesystem::remove_all(path);
            std::filesystem::create_directories(path);
        }

        ~TempDir()
        {
            std::error_code ignored {};
            std::filesystem::remove_all(path, ignored);
        }

        TempDir(const TempDir &) = delete;
        TempDir &operator = (const TempDir &) = delete;

        [[nodiscard]] const std::filesystem::path &GetPath() const noexcept
        {
            return path;
        }

    private:

        std::filesystem::path path {};
    };

    [[nodiscard]] inline Image MakeImage(const int w, const int h, const std::uint8_t value)
    {
        return {.w = w, .h = h, .pixels = std::vector<std::uint8_t>(ComputePixelOffset(w, 0, h), value)};
    }

    [[nodiscard]] inline Sprite MakeSprite(std::string name, const int w, const int h, const std::uint8_t value)
    {
        return {.name = std::move(name), .image = MakeImage(w, h, value)};
    }

    [[nodiscard]] inline std::string ReadText(const std::filesystem::path &path)
    {
        std::ifstream file(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(file), {});
    }

    inline void WriteText(const std::filesystem::path &path, const std::string_view text)
    {
        std::filesystem::create_directories(path.parent_path());
        std::ofstream file(path, std::ios::binary);
        file << text;
    }
}
