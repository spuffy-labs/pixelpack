#pragma once

#include "core/geometry.hpp"
#include "core/packing/placer.hpp"
#include <cstddef>
#include <optional>
#include <vector>

namespace pixelpack
{
    class ShelfPlacer final : public Placer
    {
    public:

        ShelfPlacer(const Size &bin, const Items &items)
            : binW {bin.w + items.padding}
            , binH {bin.h + items.padding}
            , items {items}
        {}

        [[nodiscard]] std::optional<Slot> Insert(const std::size_t item) override;

    private:

        struct Shelf
        {
            int y {0};
            int h {0};
            int used {0};
        };

        struct Choice
        {
            std::size_t shelf {0};
            int cost {0};
            bool isRotated {false};
            bool isNew {false};
            Size inflated {};
        };

        [[nodiscard]] std::optional<Choice> FindBestChoice(const std::size_t item) const noexcept;

        int binW {0};
        int binH {0};
        int nextY {0};
        const Items &items;
        std::vector<Shelf> shelves {};
    };
}
