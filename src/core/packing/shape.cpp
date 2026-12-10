#include "core/packing/shape.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace pixelpack
{
    namespace
    {
        constexpr auto kRoundingTolerance {1e-9};

        [[nodiscard]] std::int64_t ComputeCross(const Point &origin, const Point &first, const Point &second) noexcept
        {
            return std::int64_t {first.x - origin.x} * (second.y - origin.y) - std::int64_t {first.y - origin.y} * (second.x - origin.x);
        }

        [[nodiscard]] bool IsLess(const Point &lhs, const Point &rhs) noexcept
        {
            return lhs.x != rhs.x ? lhs.x < rhs.x : lhs.y < rhs.y;
        }

        [[nodiscard]] Extent ComputeColumnExtent(const std::vector<Point> &hull, const int column)
        {
            auto minY {std::numeric_limits<double>::max()};
            auto maxY {std::numeric_limits<double>::lowest()};

            for (std::size_t idx {0}; idx < hull.size(); ++idx)
            {
                const auto &start {hull[idx]};
                const auto &end {hull[(idx + 1) % hull.size()]};

                if (start.x == end.x)
                {
                    continue;
                }

                const auto &left {start.x < end.x ? start : end};
                const auto &right {start.x < end.x ? end : start};
                const auto from {std::max(static_cast<double>(column), static_cast<double>(left.x))};
                const auto to {std::min(static_cast<double>(column + 1), static_cast<double>(right.x))};

                if (from >= to)
                {
                    continue;
                }

                const auto slope {static_cast<double>(right.y - left.y) / (right.x - left.x)};

                for (const auto x : {from, to})
                {
                    const auto y {left.y + slope * (x - left.x)};
                    minY = std::min(minY, y);
                    maxY = std::max(maxY, y);
                }
            }

            if (minY > maxY)
            {
                return {};
            }

            return {.start = static_cast<int>(std::floor(minY + kRoundingTolerance)), .end = static_cast<int>(std::ceil(maxY - kRoundingTolerance))};
        }

        [[nodiscard]] std::vector<Point> BuildHull(std::vector<Point> points)
        {
            std::ranges::sort(points, IsLess);
            points.erase(std::ranges::unique(points).begin(), points.end());

            if (points.size() < 3)
            {
                return points;
            }

            std::vector<Point> hull(points.size() * 2);
            std::size_t count {0};

            for (const auto &point : points)
            {
                while (count >= 2 && ComputeCross(hull[count - 2], hull[count - 1], point) <= 0)
                {
                    --count;
                }

                hull[count++] = point;
            }

            const auto lower {count + 1};

            for (auto idx {points.size() - 1}; idx > 0; --idx)
            {
                const auto &point {points[idx - 1]};

                while (count >= lower && ComputeCross(hull[count - 2], hull[count - 1], point) <= 0)
                {
                    --count;
                }

                hull[count++] = point;
            }

            hull.resize(count - 1);
            return hull;
        }
    }

    std::vector<Point> ComputeConvexHull(const Image &image, const int threshold)
    {
        std::vector<Point> points {};

        for (int y {0}; y < image.h; ++y)
        {
            auto first {-1};
            auto last {-1};

            for (int x {0}; x < image.w; ++x)
            {
                if (image.pixels[ComputePixelOffset(image.w, x, y) + kAlphaChannel] >= threshold)
                {
                    first = first < 0 ? x : first;
                    last = x;
                }
            }

            if (first >= 0)
            {
                points.insert(points.end(), {{.x = first, .y = y}, {.x = first, .y = y + 1}, {.x = last + 1, .y = y}, {.x = last + 1, .y = y + 1}});
            }
        }

        if (points.empty())
        {
            return {{.x = 0, .y = 0}, {.x = image.w, .y = 0}, {.x = image.w, .y = image.h}, {.x = 0, .y = image.h}};
        }

        return BuildHull(std::move(points));
    }

    std::vector<Point> InflateHull(const std::vector<Point> &hull, const int amount)
    {
        std::vector<Point> points {};

        for (const auto &point : hull)
        {
            points.insert(points.end(), {{.x = point.x - amount, .y = point.y - amount}, {.x = point.x + amount, .y = point.y - amount}, {.x = point.x + amount, .y = point.y + amount}, {.x = point.x - amount, .y = point.y + amount}});
        }

        return BuildHull(std::move(points));
    }

    std::vector<Point> ClampHull(const std::vector<Point> &hull, const int w, const int h)
    {
        std::vector<Point> points {};

        for (const auto &point : hull)
        {
            points.push_back({.x = std::clamp(point.x, 0, w), .y = std::clamp(point.y, 0, h)});
        }

        return BuildHull(std::move(points));
    }

    std::vector<Extent> ComputeColumnExtents(const std::vector<Point> &hull, const int w)
    {
        std::vector<Extent> extents {};

        for (int column {0}; column < w; ++column)
        {
            extents.push_back(ComputeColumnExtent(hull, column));
        }

        return extents;
    }

    std::vector<Extent> ComputeRowExtents(const std::vector<Point> &hull, const int h)
    {
        std::vector<Point> transposed {};

        for (const auto &point : hull)
        {
            transposed.push_back({.x = point.y, .y = point.x});
        }

        return ComputeColumnExtents(transposed, h);
    }
}
