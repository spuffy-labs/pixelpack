#pragma once

#include "core/geometry.hpp"
#include "core/packing/packer.hpp"
#include <array>
#include <cstddef>
#include <span>
#include <vector>

namespace pixelpack
{
    enum class SortOrder
    {
        none,
        maxSide,
        area,
        height,
        width,
        perimeter
    };

    inline constexpr std::array kSortOrders {SortOrder::maxSide, SortOrder::area, SortOrder::height, SortOrder::width, SortOrder::perimeter};

    [[nodiscard]] SortOrder GetDefaultSortOrder(const PlacingMethod method) noexcept;
    [[nodiscard]] std::vector<std::size_t> OrderIndices(const SortOrder order, std::vector<std::size_t> indices, const std::span<const Size> sizes);
}
