#include "core/exporter/frame_geometry.hpp"

namespace pixelpack
{
    FrameGeometry ComputeFrameGeometry(const Sprite &sprite, const TrimMode trim) noexcept
    {
        if (sprite.isPlaceholder)
        {
            return {.isTrimmed = true, .source = {.w = sprite.sourceW, .h = sprite.sourceH}};
        }

        const auto isCut {sprite.image.w != sprite.sourceW || sprite.image.h != sprite.sourceH};
        const auto isDescribed {trim == TrimMode::trim || trim == TrimMode::polygon};
        const auto isKept {isDescribed || trim == TrimMode::keepPosition};

        return
        {
            .isTrimmed = isKept && isCut,
            .offset = isKept ? sprite.offset : Point {},
            .source = isDescribed ? Size {.w = sprite.sourceW, .h = sprite.sourceH} : Size {.w = sprite.image.w, .h = sprite.image.h}
        };
    }
}
