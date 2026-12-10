#pragma once

#include "core/image/sprite.hpp"
#include "core/image/transform.hpp"
#include <cstddef>
#include <span>
#include <vector>

namespace pixelpack
{
    struct StackSettings
    {
        bool shouldStackIdentical {false};
        bool shouldStackFlipped {false};
        bool shouldStackRotated {false};
    };

    struct SpriteLink
    {
        std::size_t master {0};
        Transform transform {};

        [[nodiscard]] bool operator == (const SpriteLink &) const noexcept = default;
    };

    [[nodiscard]] std::vector<SpriteLink> FindStacks(const std::span<const Sprite> sprites, const StackSettings &settings);
}
