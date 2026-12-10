#pragma once

#include "core/geometry.hpp"
#include "core/packing/placer.hpp"
#include <cstddef>
#include <optional>

namespace pixelpack
{
    class GridPlacer final : public Placer
    {
    public:

        GridPlacer(const Size &bin, const Items &items);

        [[nodiscard]] std::optional<Slot> Insert(const std::size_t item) override;

    private:

        int columns {0};
        int capacity {0};
        int count {0};
        const Items &items;
        Size cell {};
    };
}
