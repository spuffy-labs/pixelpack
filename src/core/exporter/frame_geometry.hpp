#pragma once

#include "core/geometry.hpp"
#include "core/image/sprite.hpp"
#include "core/image/trim.hpp"

namespace pixelpack
{
    struct FrameGeometry
    {
        bool isTrimmed {false};
        Point offset {};
        Size source {};
    };

    [[nodiscard]] FrameGeometry ComputeFrameGeometry(const Sprite &sprite, const TrimMode trim) noexcept;
}
