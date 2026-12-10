#pragma once

#include "core/geometry.hpp"
#include "core/packing/packer.hpp"
#include "core/packing/placer.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <span>
#include <stop_token>
#include <utility>
#include <vector>

namespace pixelpack
{
    struct PackPlan
    {
        Heuristic fit {Heuristic::best};
        std::vector<std::size_t> order {};
    };

    struct SearchEffort
    {
        int planCount {1};
        int sweepSteps {0};
    };

    struct SheetAttempt
    {
        Size size {};
        std::vector<Slot> slots {};
    };

    class PlanJob
    {
    public:

        PlanJob(const std::int64_t lowerBound, const int border, const Items &items, const PlacingMethod method, std::vector<PackPlan> plans, const std::stop_token stop)
            : lowerBound {lowerBound}
            , border {border}
            , items {items}
            , method {method}
            , plans {std::move(plans)}
            , stop {stop}
        {}

        [[nodiscard]] std::optional<SheetAttempt> Try(const Size &candidate);
        void Rank(const Size &strip, const int count);

    private:

        [[nodiscard]] int ComputeBottom(const PackPlan &plan, const Size &strip) const;
        [[nodiscard]] std::optional<SheetAttempt> TryPlansInOrder(const Size &candidate) const;
        [[nodiscard]] std::optional<SheetAttempt> TryPlansInParallel(const Size &candidate, const std::size_t workerCount) const;
        [[nodiscard]] std::optional<SheetAttempt> TryPlanBatch(const Size &candidate, const std::size_t first, const std::size_t count) const;
        [[nodiscard]] std::optional<SheetAttempt> Place(const PackPlan &plan, const Size &candidate) const;

        std::int64_t lowerBound {0};
        int border {0};
        const Items &items;
        PlacingMethod method {PlacingMethod::maxRects};
        std::vector<PackPlan> plans {};
        std::stop_token stop {};
        std::set<std::pair<int, int>> failedCandidates {};
    };

    [[nodiscard]] std::int64_t ComputeLowerBound(const Items &items, const PlacingMethod method, const std::span<const std::size_t> order);
    [[nodiscard]] SearchEffort GetSearchEffort(const PackMode mode) noexcept;
    [[nodiscard]] std::vector<PackPlan> MakePlans(const PackSettings &settings, const std::vector<std::size_t> &taken, const std::span<const Size> sizes);
}
