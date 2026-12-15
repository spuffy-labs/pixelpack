#pragma once

#include "core/geometry.hpp"
#include "core/image/image.hpp"
#include "core/image/nine_slice.hpp"
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace pixelpack
{
    struct Sprite
    {
        int fileW {0};
        int fileH {0};
        int sourceW {0};
        int sourceH {0};
        double scale {1.0};
        bool isPlaceholder {false};
        std::string name {};
        Image image {};
        std::vector<Point> hull {};
        Point offset {};
        std::filesystem::path path {};
        std::optional<NineSlice> slice {};
    };
}
