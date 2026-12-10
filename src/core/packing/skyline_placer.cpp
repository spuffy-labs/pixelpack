#include "core/packing/skyline_placer.hpp"

namespace pixelpack
{
    std::optional<Slot> SkylinePlacer::Insert(const std::size_t item)
    {
        const auto best {FindBestSpot(item)};

        if (!best)
        {
            return std::nullopt;
        }

        const auto &profile {items.profiles[item][best->isRotated ? 1 : 0]};

        RaiseSkyline(profile, *best);
        return Slot {.isRotated = best->isRotated, .rect = {.x = best->x, .y = best->y, .w = profile.size.w, .h = profile.size.h}};
    }

    int SkylinePlacer::FindRestingY(const Profile &profile, const int x, const int limit) const noexcept
    {
        auto y {0};

        for (int column {profile.first}; column <= profile.last && y + profile.depth <= limit; ++column)
        {
            const auto idx {static_cast<std::size_t>(column)};

            if (profile.bottom[idx] >= 0)
            {
                y = std::max(y, sky[static_cast<std::size_t>(x + column)] - profile.top[idx]);
            }
        }

        return y;
    }

    std::optional<SkylinePlacer::Spot> SkylinePlacer::FindBestSpot(const std::size_t item) const noexcept
    {
        std::optional<Spot> best {};

        for (const auto isRotated : {false, true})
        {
            if (isRotated && !items.CanRotate(item))
            {
                continue;
            }

            const auto &profile {items.profiles[item][isRotated ? 1 : 0]};

            for (int x {0}; x + profile.size.w <= bin.w; ++x)
            {
                const auto limit {best ? best->score - 1 : bin.h};
                const auto y {FindRestingY(profile, x, limit)};

                if (y + profile.depth <= limit)
                {
                    best = Spot {.x = x, .y = y, .score = y + profile.depth, .isRotated = isRotated};
                }
            }
        }

        return best;
    }

    void SkylinePlacer::RaiseSkyline(const Profile &profile, const Spot &spot)
    {
        for (int column {profile.first - items.padding}; column <= profile.last + items.padding; ++column)
        {
            const auto target {spot.x + column};
            const auto source {static_cast<std::size_t>(std::clamp(column, profile.first, profile.last))};

            if (target >= 0 && target < bin.w && profile.bottom[source] >= 0)
            {
                auto &height {sky[static_cast<std::size_t>(target)]};
                height = std::max(height, spot.y + profile.bottom[source] + items.padding);
            }
        }
    }
}
