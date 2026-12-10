#include "core/packing/ordering.hpp"
#include <utility>

namespace pixelpack
{
    namespace
    {
        [[nodiscard]] std::pair<std::int64_t, std::int64_t> ComputeSortKey(const SortOrder order, const Size &size) noexcept
        {
            const std::int64_t longSide {std::max(size.w, size.h)};

            switch (order)
            {
            case SortOrder::area: return {size.ComputeArea(), longSide};
            case SortOrder::height: return {size.h, size.w};
            case SortOrder::width: return {size.w, size.h};
            case SortOrder::perimeter: return {std::int64_t {size.w} + size.h, longSide};
            case SortOrder::maxSide: return {longSide, size.ComputeArea()};
            case SortOrder::none: return {longSide, size.ComputeArea()};
            }

            std::unreachable();
        }
    }

    SortOrder GetDefaultSortOrder(const PlacingMethod method) noexcept
    {
        switch (method)
        {
        case PlacingMethod::grid: return SortOrder::none;
        case PlacingMethod::basic: return SortOrder::height;
        case PlacingMethod::maxRects: return SortOrder::maxSide;
        case PlacingMethod::polygon: return SortOrder::maxSide;
        }

        std::unreachable();
    }

    std::vector<std::size_t> OrderIndices(const SortOrder order, std::vector<std::size_t> indices, const std::span<const Size> sizes)
    {
        if (order == SortOrder::none)
        {
            return indices;
        }

        const auto IsLarger = [&sizes, order](const std::size_t first, const std::size_t second)
        {
            const auto firstKey {ComputeSortKey(order, sizes[first])};
            const auto secondKey {ComputeSortKey(order, sizes[second])};
            return firstKey != secondKey
                ? firstKey > secondKey
                : first < second;
        };

        std::ranges::sort(indices, IsLarger);
        return indices;
    }
}
