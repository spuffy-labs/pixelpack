#include "core/packing/grid_placer.hpp"

namespace pixelpack
{
    GridPlacer::GridPlacer(const Size &bin, const Items &items)
        : items {items}
    {
        for (const auto &size : items.sizes)
        {
            cell = {.w = std::max(cell.w, size.w + items.padding), .h = std::max(cell.h, size.h + items.padding)};
        }

        capacity = (bin.w + items.padding) / cell.w * ((bin.h + items.padding) / cell.h);
        columns = (bin.w + items.padding) / cell.w;
    }

    std::optional<Slot> GridPlacer::Insert(const std::size_t item)
    {
        if (count >= capacity)
        {
            return std::nullopt;
        }

        const auto &size {items.sizes[item]};
        const Slot slot {.isRotated = false, .rect = {.x = count % columns * cell.w, .y = count / columns * cell.h, .w = size.w, .h = size.h}};

        ++count;
        return slot;
    }
}
