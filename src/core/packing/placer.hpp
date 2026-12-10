#pragma once

#include "core/geometry.hpp"
#include "core/packing/packer.hpp"
#include "core/packing/profile.hpp"
#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

namespace pixelpack
{
    struct Slot
    {
        bool isRotated {false};
        Rect rect {};
    };

    struct Items
    {
        int padding {0};
        bool canRotate {false};
        std::vector<Size> sizes {};
        std::vector<bool> upright {};
        std::vector<std::array<Profile, 2>> profiles {};

        [[nodiscard]] bool CanRotate(const std::size_t item) const noexcept
        {
            return canRotate && (upright.empty() || !upright[item]) && sizes[item].w != sizes[item].h;
        }
    };

    class Placer
    {
    public:

        virtual ~Placer() = default;

        [[nodiscard]] virtual std::optional<Slot> Insert(const std::size_t item) = 0;
    };

    [[nodiscard]] Size OrientSize(const Size &size, const bool isRotated) noexcept;
    [[nodiscard]] std::unique_ptr<Placer> MakePlacer(const PlacingMethod method, const Size &bin, const Items &items, const Heuristic fit = Heuristic::shortSide);
}
