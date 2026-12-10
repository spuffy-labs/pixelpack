#include "core/packing/plan_job.hpp"
#include "core/packing/ordering.hpp"
#include <future>
#include <limits>
#include <ranges>
#include <thread>
#include <utility>

namespace pixelpack
{
    namespace
    {
        constexpr auto kDefaultPlanCount {3};
        constexpr auto kDefaultSweepSteps {32};
        constexpr auto kBestSweepSteps {128};
        constexpr auto kMaxWorkerCount {4U};
        constexpr std::size_t kMinParallelPlanCount {5};
        constexpr std::array kFitHeuristics {Heuristic::shortSide, Heuristic::longSide, Heuristic::area, Heuristic::bottomLeft, Heuristic::contactPoint};
    }

    std::optional<SheetAttempt> PlanJob::Try(const Size &candidate)
    {
        if (failedCandidates.contains({candidate.w, candidate.h}))
        {
            return std::nullopt;
        }

        const auto workerCount {std::min<std::size_t>(plans.size(), std::min(kMaxWorkerCount, std::thread::hardware_concurrency()))};
        const auto shouldRunInParallel {workerCount >= 2 && plans.size() >= kMinParallelPlanCount};
        auto attempt {shouldRunInParallel ? TryPlansInParallel(candidate, workerCount) : TryPlansInOrder(candidate)};

        if (attempt)
        {
            return attempt;
        }

        if (!stop.stop_requested())
        {
            failedCandidates.emplace(candidate.w, candidate.h);
        }

        return std::nullopt;
    }

    void PlanJob::Rank(const Size &strip, const int count)
    {
        std::vector<std::pair<int, PackPlan>> scored {};

        for (auto &plan : plans)
        {
            scored.emplace_back(ComputeBottom(plan, strip), std::move(plan));
        }

        std::ranges::stable_sort(scored, {}, &std::pair<int, PackPlan>::first);
        plans.clear();

        for (auto &[bottom, plan] : scored | std::views::take(count))
        {
            plans.push_back(std::move(plan));
        }
    }

    int PlanJob::ComputeBottom(const PackPlan &plan, const Size &strip) const
    {
        const auto attempt {Place(plan, strip)};
        const auto ComputeSlotBottom = [](const Slot &slot)
        {
            return slot.rect.y + slot.rect.h;
        };

        return attempt ? std::ranges::max(attempt->slots | std::views::transform(ComputeSlotBottom)) : std::numeric_limits<int>::max();
    }

    std::optional<SheetAttempt> PlanJob::TryPlansInOrder(const Size &candidate) const
    {
        for (const auto &plan : plans)
        {
            if (auto attempt {Place(plan, candidate)})
            {
                return attempt;
            }
        }

        return std::nullopt;
    }

    std::optional<SheetAttempt> PlanJob::TryPlansInParallel(const Size &candidate, const std::size_t workerCount) const
    {
        for (std::size_t first {0}; first < plans.size(); first += workerCount)
        {
            if (auto attempt {TryPlanBatch(candidate, first, std::min(workerCount, plans.size() - first))})
            {
                return attempt;
            }
        }

        return std::nullopt;
    }

    std::optional<SheetAttempt> PlanJob::TryPlanBatch(const Size &candidate, const std::size_t first, const std::size_t count) const
    {
        std::vector<std::optional<SheetAttempt>> attempts(count);
        std::vector<std::future<std::optional<SheetAttempt>>> workers {};
        workers.reserve(count - 1);

        for (std::size_t offset {1}; offset < count; ++offset)
        {
            const auto PlaceOffset = [this, &candidate, first, offset]
            {
                return Place(plans[first + offset], candidate);
            };

            workers.push_back(std::async(std::launch::async, PlaceOffset));
        }

        attempts[0] = Place(plans[first], candidate);

        for (std::size_t offset {1}; offset < count; ++offset)
        {
            attempts[offset] = workers[offset - 1].get();
        }

        for (auto &attempt : attempts)
        {
            if (attempt)
            {
                return attempt;
            }
        }

        return std::nullopt;
    }

    std::optional<SheetAttempt> PlanJob::Place(const PackPlan &plan, const Size &candidate) const
    {
        const auto padding {method == PlacingMethod::polygon ? 0 : items.padding};
        const Size inner {.w = candidate.w - 2 * border, .h = candidate.h - 2 * border};
        const Size bin {.w = inner.w + padding, .h = inner.h + padding};

        if (inner.w <= 0 || inner.h <= 0 || bin.ComputeArea() < lowerBound)
        {
            return std::nullopt;
        }

        const auto placer {MakePlacer(method, inner, items, plan.fit)};
        std::vector<Slot> slots(items.sizes.size());

        for (const std::size_t idx : plan.order)
        {
            const auto slot {stop.stop_requested() ? std::nullopt : placer->Insert(idx)};

            if (!slot)
            {
                return std::nullopt;
            }

            slots[idx] = *slot;
            slots[idx].rect.x += border;
            slots[idx].rect.y += border;
        }

        return SheetAttempt {.size = candidate, .slots = std::move(slots)};
    }

    std::int64_t ComputeLowerBound(const Items &items, const PlacingMethod method, const std::span<const std::size_t> order)
    {
        std::int64_t total {0};

        for (const auto idx : order)
        {
            total += method == PlacingMethod::polygon
                ? items.profiles[idx][0].area
                : Size {.w = items.sizes[idx].w + items.padding, .h = items.sizes[idx].h + items.padding}.ComputeArea();
        }

        return total;
    }

    SearchEffort GetSearchEffort(const PackMode mode) noexcept
    {
        switch (mode)
        {
        case PackMode::fast: return {.planCount = 1, .sweepSteps = 0};
        case PackMode::best: return {.planCount = std::numeric_limits<int>::max(), .sweepSteps = kBestSweepSteps};
        case PackMode::good: return {.planCount = kDefaultPlanCount, .sweepSteps = kDefaultSweepSteps};
        }

        std::unreachable();
    }

    std::vector<PackPlan> MakePlans(const PackSettings &settings, const std::vector<std::size_t> &taken, const std::span<const Size> sizes)
    {
        if (settings.method != PlacingMethod::maxRects || settings.mode == PackMode::fast)
        {
            return {PackPlan {.fit = settings.heuristic, .order = OrderIndices(GetDefaultSortOrder(settings.method), taken, sizes)}};
        }

        const auto heuristics {settings.heuristic == Heuristic::best ? std::span<const Heuristic> {kFitHeuristics} : std::span {&settings.heuristic, 1}};
        std::vector<PackPlan> plans {};

        for (const auto order : kSortOrders)
        {
            const auto orderedIndices {OrderIndices(order, taken, sizes)};

            for (const auto fit : heuristics)
            {
                plans.push_back({.fit = fit, .order = orderedIndices});
            }
        }

        return plans;
    }
}
