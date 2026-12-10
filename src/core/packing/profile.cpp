#include "core/packing/profile.hpp"
#include "core/image/transform.hpp"
#include "core/packing/shape.hpp"

namespace pixelpack
{
    namespace
    {
        [[nodiscard]] Profile MakeProfile(const std::vector<Point> &hull, const Size &size)
        {
            Profile profile {.size = size, .top = std::vector<int>(static_cast<std::size_t>(size.w), 0), .bottom = std::vector<int>(static_cast<std::size_t>(size.w), size.h)};

            if (hull.empty())
            {
                profile.last = size.w - 1;
                profile.depth = size.h;
                profile.area = size.ComputeArea();
                return profile;
            }

            const auto extents {ComputeColumnExtents(hull, size.w)};
            auto isFirstFound {false};

            for (int column {0}; column < size.w; ++column)
            {
                const auto idx {static_cast<std::size_t>(column)};
                const auto &extent {extents[idx]};

                if (extent.IsEmpty())
                {
                    profile.top[idx] = 0;
                    profile.bottom[idx] = -1;
                    continue;
                }

                profile.top[idx] = std::max(0, extent.start);
                profile.bottom[idx] = std::min(size.h, extent.end);
                profile.depth = std::max(profile.depth, profile.bottom[idx]);
                profile.area += profile.bottom[idx] - profile.top[idx];
                profile.first = isFirstFound ? profile.first : column;
                profile.last = column;
                isFirstFound = true;
            }

            return profile;
        }
    }

    std::array<Profile, 2> MakeProfiles(const std::vector<Point> &hull, const Size &size)
    {
        std::vector<Point> rotated {};

        for (const auto &point : hull)
        {
            rotated.push_back(MapPoint({.turns = 1, .isFlipped = false}, point, size.w, size.h, 0));
        }

        return {MakeProfile(hull, size), MakeProfile(rotated, {.w = size.h, .h = size.w})};
    }
}
