#pragma once

#include "core/geometry.hpp"
#include "core/packing/packer.hpp"
#include "core/packing/plan_job.hpp"
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace pixelpack
{
    struct SheetLimits
    {
        int w {0};
        int h {0};
        bool isFixedW {false};
        bool isFixedH {false};
    };

    [[nodiscard]] Size MakeStrip(const std::int64_t area, const SheetLimits &limits, const PackSettings &settings, const Size &minSize) noexcept;
    [[nodiscard]] SheetLimits ResolveLimits(const PackSettings &settings) noexcept;
    [[nodiscard]] std::optional<SheetAttempt> FitSheet(PlanJob &job, const std::span<const Size> candidates, const SheetLimits &limits, const PackSettings &settings, const Size &minSize);
    [[nodiscard]] std::vector<Size> BuildCandidates(const SheetLimits &limits, const PackSettings &settings);
}
