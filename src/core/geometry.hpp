#pragma once

#include <cstdint>

namespace pixelpack
{
    struct Point
    {
        int x {0};
        int y {0};

        [[nodiscard]] bool operator == (const Point &) const noexcept = default;
    };

    struct Size
    {
        int w {0};
        int h {0};

        [[nodiscard]] std::int64_t ComputeArea() const noexcept
        {
            return std::int64_t {w} * h;
        }
    };

    struct Rect
    {
        int x {0};
        int y {0};
        int w {0};
        int h {0};

        [[nodiscard]] bool operator == (const Rect &) const noexcept = default;
    };
}
