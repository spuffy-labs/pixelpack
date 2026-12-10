#pragma once

#include "core/geometry.hpp"
#include "core/packing/placer.hpp"
#include "core/packing/profile.hpp"
#include <cstddef>
#include <optional>
#include <vector>

namespace pixelpack
{
    class SkylinePlacer final : public Placer
    {
    public:

        SkylinePlacer(const Size &bin, const Items &items)
            : items {items}
            , bin {bin}
            , sky(static_cast<std::size_t>(bin.w), 0)
        {}

        [[nodiscard]] std::optional<Slot> Insert(const std::size_t item) override;

    private:

        struct Spot
        {
            int x {0};
            int y {0};
            int score {0};
            bool isRotated {false};
        };

        [[nodiscard]] int FindRestingY(const Profile &profile, const int x, const int limit) const noexcept;
        [[nodiscard]] std::optional<Spot> FindBestSpot(const std::size_t item) const noexcept;
        void RaiseSkyline(const Profile &profile, const Spot &spot);

        const Items &items;
        Size bin {};
        std::vector<int> sky {};
    };
}
