#pragma once

#include "core/geometry.hpp"
#include <array>
#include <cstdint>
#include <vector>

namespace pixelpack
{
    struct Profile
    {
        int first {0};
        int last {0};
        int depth {0};
        std::int64_t area {0};
        Size size {};
        std::vector<int> top {};
        std::vector<int> bottom {};
    };

    [[nodiscard]] std::array<Profile, 2> MakeProfiles(const std::vector<Point> &hull, const Size &size);
}
