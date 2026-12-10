#pragma once

#include "core/image/image.hpp"
#include "core/image/sprite.hpp"
#include "core/packing/packer.hpp"
#include "core/packing/stacking.hpp"
#include <expected>
#include <span>
#include <string>
#include <vector>

namespace pixelpack
{
    struct ComposeSettings
    {
        int extrude {0};
        int rotationTurns {1};
        bool isMasked {false};
    };

    [[nodiscard]] std::expected<std::vector<Image>, std::string> ComposeAtlas(const std::span<const Sprite> sprites, const std::span<const SpriteLink> links, const PackResult &result, const ComposeSettings &settings = {});
}
