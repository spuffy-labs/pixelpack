#pragma once

#include "core/geometry.hpp"
#include "core/image/image.hpp"
#include <array>

namespace pixelpack
{
    struct Transform
    {
        int turns {0};
        bool isFlipped {false};

        [[nodiscard]] bool operator == (const Transform &) const noexcept = default;
    };

    inline constexpr Transform kQuarterTurn {.turns = 1, .isFlipped = false};

    inline constexpr std::array<Transform, 8> kTransforms
    {{
        {.turns = 0, .isFlipped = false},
        {.turns = 0, .isFlipped = true},
        {.turns = 2, .isFlipped = true},
        {.turns = 2, .isFlipped = false},
        {.turns = 1, .isFlipped = false},
        {.turns = 3, .isFlipped = false},
        {.turns = 1, .isFlipped = true},
        {.turns = 3, .isFlipped = true}
    }};

    [[nodiscard]] Point MapPoint(const Transform &transform, const Point &point, const int w, const int h, const int edge) noexcept;
    [[nodiscard]] Image ApplyTransform(const Image &image, const Transform &transform);
}
