#include "core/packing/placer.hpp"
#include "core/packing/grid_placer.hpp"
#include "core/packing/max_rects_placer.hpp"
#include "core/packing/shelf_placer.hpp"
#include "core/packing/skyline_placer.hpp"
#include <utility>

namespace pixelpack
{
    Size OrientSize(const Size &size, const bool isRotated) noexcept
    {
        return isRotated ? Size {.w = size.h, .h = size.w} : size;
    }

    std::unique_ptr<Placer> MakePlacer(const PlacingMethod method, const Size &bin, const Items &items, const Heuristic fit)
    {
        switch (method)
        {
        case PlacingMethod::basic: return std::make_unique<ShelfPlacer>(bin, items);
        case PlacingMethod::grid: return std::make_unique<GridPlacer>(bin, items);
        case PlacingMethod::polygon: return std::make_unique<SkylinePlacer>(bin, items);
        case PlacingMethod::maxRects: return std::make_unique<MaxRectsPlacer>(bin, items, fit);
        }

        std::unreachable();
    }
}
