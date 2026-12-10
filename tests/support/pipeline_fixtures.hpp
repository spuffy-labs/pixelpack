#pragma once

#include "core/project/project.hpp"
#include "core/texture/texture.hpp"
#include "support/test_helpers.hpp"
#include <doctest/doctest.h>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace pixelpack::test
{
    [[nodiscard]] inline ProjectSettings MakeProjectSettings(const std::filesystem::path &input, const std::filesystem::path &output)
    {
        const std::vector<std::filesystem::path> folders {input};
        return {.smartFolders = input.empty() ? std::vector<std::filesystem::path> {} : folders, .output = output};
    }

    inline void WriteSprite(const std::filesystem::path &path, const int w, const int h, const std::uint8_t value)
    {
        std::filesystem::create_directories(path.parent_path());
        REQUIRE(WriteTexture(MakeImage(w, h, value), path).has_value());
    }

    inline void WriteSampleSprites(const std::filesystem::path &dir)
    {
        WriteSprite(dir / "a.png", 8, 8, 10);
        WriteSprite(dir / "sub" / "b.PNG", 4, 4, 20);
        WriteText(dir / "notes.txt", "not an image");
    }
}
