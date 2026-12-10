#pragma once

#include "core/geometry.hpp"
#include "core/image/image.hpp"
#include <vector>

namespace pixelpack
{
    struct Extent
    {
        int start {0};
        int end {-1};

        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return end < start;
        }
    };

    [[nodiscard]] std::vector<Point> ComputeConvexHull(const Image &image, const int threshold = 1);
    [[nodiscard]] std::vector<Point> InflateHull(const std::vector<Point> &hull, const int amount);
    [[nodiscard]] std::vector<Point> ClampHull(const std::vector<Point> &hull, const int w, const int h);
    [[nodiscard]] std::vector<Extent> ComputeColumnExtents(const std::vector<Point> &hull, const int w);
    [[nodiscard]] std::vector<Extent> ComputeRowExtents(const std::vector<Point> &hull, const int h);
}
