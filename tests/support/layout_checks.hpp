#pragma once

#include "core/geometry.hpp"
#include "core/packing/packer.hpp"
#include <cstddef>
#include <span>
#include <vector>

namespace pixelpack::test
{
    inline constexpr auto kManySpriteCount {40};
    inline constexpr auto kWidthStep {7};
    inline constexpr auto kWidthRange {31};
    inline constexpr auto kHeightStep {13};
    inline constexpr auto kHeightRange {29};

    [[nodiscard]] inline bool HasOverlap(const Rect &lhs, const Rect &rhs)
    {
        return lhs.x < rhs.x + rhs.w && rhs.x < lhs.x + lhs.w
            && lhs.y < rhs.y + rhs.h && rhs.y < lhs.y + lhs.h;
    }

    [[nodiscard]] inline bool IsInsideSheet(const Placement &placement, const PackResult &result)
    {
        const auto &sheet {result.sheets[placement.sheet]};
        const auto &rect {placement.rect};

        return rect.x >= 0
            && rect.y >= 0
            && rect.x + rect.w <= sheet.w
            && rect.y + rect.h <= sheet.h;
    }

    [[nodiscard]] inline Rect InflateRect(const Rect &rect, const int margin)
    {
        return {.x = rect.x, .y = rect.y, .w = rect.w + margin, .h = rect.h + margin};
    }

    [[nodiscard]] inline bool HasPaddedOverlap(const Placement &placement, const Placement &other, const int padding)
    {
        if (other.sheet != placement.sheet)
        {
            return false;
        }

        return HasOverlap(InflateRect(placement.rect, padding), other.rect) || HasOverlap(InflateRect(other.rect, padding), placement.rect);
    }

    [[nodiscard]] inline bool IsValidPlacement(const Placement &placement, const Size &size, const PackResult &result)
    {
        const auto w {placement.isRotated ? size.h : size.w};
        const auto h {placement.isRotated ? size.w : size.h};

        return placement.rect.w == w && placement.rect.h == h && IsInsideSheet(placement, result);
    }

    [[nodiscard]] inline bool IsValidLayout(const PackResult &result, const std::span<const Size> sizes, const int padding)
    {
        if (result.placements.size() != sizes.size())
        {
            return false;
        }

        for (std::size_t first {0}; first < sizes.size(); ++first)
        {
            const auto &placement {result.placements[first]};

            if (!IsValidPlacement(placement, sizes[first], result))
            {
                return false;
            }

            for (std::size_t second {first + 1}; second < sizes.size(); ++second)
            {
                if (HasPaddedOverlap(placement, result.placements[second], padding))
                {
                    return false;
                }
            }
        }

        return true;
    }

    [[nodiscard]] inline std::vector<Rect> CollectRects(const PackResult &result)
    {
        std::vector<Rect> rects {};

        for (const auto &placement : result.placements)
        {
            rects.push_back(placement.rect);
        }

        return rects;
    }

    [[nodiscard]] inline std::vector<Size> MakeManySizes()
    {
        std::vector<Size> sizes {};

        for (int idx {0}; idx < kManySpriteCount; ++idx)
        {
            sizes.push_back({.w = idx * kWidthStep % kWidthRange + 1, .h = idx * kHeightStep % kHeightRange + 1});
        }

        return sizes;
    }
}
