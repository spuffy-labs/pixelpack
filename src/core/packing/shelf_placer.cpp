#include "core/packing/shelf_placer.hpp"

namespace pixelpack
{
    std::optional<Slot> ShelfPlacer::Insert(const std::size_t item)
    {
        const auto best {FindBestChoice(item)};

        if (!best)
        {
            return std::nullopt;
        }

        if (best->isNew)
        {
            shelves.push_back({.y = nextY, .h = best->inflated.h, .used = 0});
            nextY += best->inflated.h;
        }

        auto &shelf {shelves[best->shelf]};
        const Slot slot {.isRotated = best->isRotated, .rect = {.x = shelf.used, .y = shelf.y, .w = best->inflated.w - items.padding, .h = best->inflated.h - items.padding}};

        shelf.used += best->inflated.w;
        return slot;
    }

    std::optional<ShelfPlacer::Choice> ShelfPlacer::FindBestChoice(const std::size_t item) const noexcept
    {
        std::optional<Choice> best {};

        const auto Consider = [&best](const Choice &choice)
        {
            const auto isBetter {!best || (choice.isNew != best->isNew ? !choice.isNew : choice.cost < best->cost)};
            best = isBetter ? choice : best;
        };

        for (const auto isRotated : {false, true})
        {
            if (isRotated && !items.CanRotate(item))
            {
                continue;
            }

            const auto real {OrientSize(items.sizes[item], isRotated)};
            const Size inflated {.w = real.w + items.padding, .h = real.h + items.padding};

            if (inflated.w > binW)
            {
                continue;
            }

            for (std::size_t idx {0}; idx < shelves.size(); ++idx)
            {
                if (inflated.h <= shelves[idx].h && shelves[idx].used + inflated.w <= binW)
                {
                    Consider({.shelf = idx, .cost = shelves[idx].h - inflated.h, .isRotated = isRotated, .isNew = false, .inflated = inflated});
                }
            }

            if (nextY + inflated.h <= binH)
            {
                Consider({.shelf = shelves.size(), .cost = inflated.h, .isRotated = isRotated, .isNew = true, .inflated = inflated});
            }
        }

        return best;
    }
}
