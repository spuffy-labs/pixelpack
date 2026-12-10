#include "core/image/transform.hpp"
#include <algorithm>

namespace pixelpack
{
    Point MapPoint(const Transform &transform, const Point &point, const int w, const int h, const int edge) noexcept
    {
        const auto x {transform.isFlipped ? w - edge - point.x : point.x};
        const auto y {point.y};

        switch (transform.turns)
        {
        case 1: return {.x = h - edge - y, .y = x};
        case 2: return {.x = w - edge - x, .y = h - edge - y};
        case 3: return {.x = y, .y = w - edge - x};
        default: return {.x = x, .y = y};
        }
    }

    Image ApplyTransform(const Image &image, const Transform &transform)
    {
        const auto isSwapped {transform.turns % 2 != 0};
        Image result {.w = isSwapped ? image.h : image.w, .h = isSwapped ? image.w : image.h};

        result.pixels.resize(image.pixels.size());

        for (int y {0}; y < image.h; ++y)
        {
            for (int x {0}; x < image.w; ++x)
            {
                const auto target {MapPoint(transform, {.x = x, .y = y}, image.w, image.h, 1)};
                const auto *const source {image.pixels.data() + ComputePixelOffset(image.w, x, y)};

                std::copy_n(source, kChannelCount, result.pixels.data() + ComputePixelOffset(result.w, target.x, target.y));
            }
        }

        return result;
    }
}
