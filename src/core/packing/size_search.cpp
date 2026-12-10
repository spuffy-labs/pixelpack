#include "core/packing/size_search.hpp"
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <tuple>
#include <utility>

namespace pixelpack
{
    namespace
    {
        enum class Axis
        {
            w,
            h,
            both
        };

        constexpr auto kSizeMultiple {4};
        constexpr std::int64_t kAreaTolerancePercent {1};

        struct Selection
        {
            std::int64_t smallestArea {0};
            SheetAttempt best {};
        };

        [[nodiscard]] std::int64_t ComputeAreaLimit(const std::int64_t area) noexcept
        {
            return area * (100 + kAreaTolerancePercent) / 100;
        }

        [[nodiscard]] double ComputeAspect(const Size &size) noexcept
        {
            return static_cast<double>(std::max(size.w, size.h)) / static_cast<double>(std::min(size.w, size.h));
        }

        [[nodiscard]] Selection MakeSelection(SheetAttempt attempt)
        {
            return {.smallestArea = attempt.size.ComputeArea(), .best = std::move(attempt)};
        }

        void Offer(Selection &selection, SheetAttempt attempt)
        {
            const auto area {attempt.size.ComputeArea()};
            selection.smallestArea = std::min(selection.smallestArea, area);

            const auto limit {ComputeAreaLimit(selection.smallestArea)};
            const auto isBestTooLarge {selection.best.size.ComputeArea() > limit};
            const auto isMoreSquare {area <= limit && ComputeAspect(attempt.size) < ComputeAspect(selection.best.size)};

            if (isBestTooLarge || isMoreSquare)
            {
                selection.best = std::move(attempt);
            }
        }

        [[nodiscard]] int FloorToConstraint(const int limit, const SizeConstraint constraint) noexcept
        {
            switch (constraint)
            {
            case SizeConstraint::multipleOf4: return limit / kSizeMultiple * kSizeMultiple;
            case SizeConstraint::powerOfTwo: return static_cast<int>(std::bit_floor(static_cast<unsigned>(limit)));
            case SizeConstraint::any: return limit;
            }

            std::unreachable();
        }

        [[nodiscard]] int CeilToConstraint(const int value, const SizeConstraint constraint) noexcept
        {
            switch (constraint)
            {
            case SizeConstraint::multipleOf4: return (value + kSizeMultiple - 1) / kSizeMultiple * kSizeMultiple;
            case SizeConstraint::powerOfTwo: return static_cast<int>(std::bit_ceil(static_cast<unsigned>(value)));
            case SizeConstraint::any: return value;
            }

            std::unreachable();
        }

        [[nodiscard]] int GetMinSide(const Size &minSize, const Axis axis) noexcept
        {
            switch (axis)
            {
            case Axis::w: return minSize.w;
            case Axis::h: return minSize.h;
            case Axis::both: return std::max(minSize.w, minSize.h);
            }

            std::unreachable();
        }

        [[nodiscard]] Size ResizeAxis(const Size &size, const Axis axis, const int value) noexcept
        {
            switch (axis)
            {
            case Axis::w: return {.w = value, .h = size.h};
            case Axis::h: return {.w = size.w, .h = value};
            case Axis::both: return {.w = value, .h = value};
            }

            std::unreachable();
        }

        [[nodiscard]] SheetAttempt Shrink(PlanJob &job, SheetAttempt best, const Axis axis, const int step, const Size &minSize)
        {
            auto lowStep {(GetMinSide(minSize, axis) + step - 1) / step};
            auto highStep {(axis == Axis::h ? best.size.h : best.size.w) / step};

            while (lowStep < highStep)
            {
                const auto middleStep {(lowStep + highStep) / 2};

                if (auto found {job.Try(ResizeAxis(best.size, axis, middleStep * step))})
                {
                    best = std::move(*found);
                    highStep = middleStep;
                    continue;
                }

                lowStep = middleStep + 1;
            }

            return best;
        }

        [[nodiscard]] SheetAttempt Sweep(PlanJob &job, const SheetLimits &limits, const PackSettings &settings, const int step, const Size &minSize, Selection selection)
        {
            const auto steps {GetSearchEffort(settings.mode).sweepSteps};

            if (steps == 0)
            {
                return std::move(selection.best);
            }

            const auto first {CeilToConstraint(minSize.w, settings.constraint)};
            const auto last {FloorToConstraint(limits.w, settings.constraint)};
            const auto maxH {FloorToConstraint(limits.h, settings.constraint)};
            const auto stride {std::max(step, (last - first) / steps / step * step)};

            for (auto w {first}; w <= last; w += stride)
            {
                const auto fitting {static_cast<int>(std::min<std::int64_t>(maxH, ComputeAreaLimit(selection.smallestArea) / w))};
                const auto h {fitting / step * step};
                auto found {h >= minSize.h ? job.Try({.w = w, .h = h}) : std::nullopt};

                if (found)
                {
                    Offer(selection, Shrink(job, std::move(*found), Axis::h, step, minSize));
                }
            }

            return std::move(selection.best);
        }

        [[nodiscard]] SheetAttempt Refine(PlanJob &job, const SheetLimits &limits, const PackSettings &settings, const Size &minSize, SheetAttempt best)
        {
            const auto step {settings.constraint == SizeConstraint::multipleOf4 ? kSizeMultiple : 1};

            if (limits.isFixedW && limits.isFixedH)
            {
                return best;
            }

            if (settings.shouldForceSquare)
            {
                return Shrink(job, std::move(best), Axis::both, step, minSize);
            }

            if (limits.isFixedW)
            {
                return Shrink(job, std::move(best), Axis::h, step, minSize);
            }

            if (limits.isFixedH)
            {
                return Shrink(job, std::move(best), Axis::w, step, minSize);
            }

            auto selection {MakeSelection(Shrink(job, Shrink(job, best, Axis::w, step, minSize), Axis::h, step, minSize))};
            Offer(selection, Shrink(job, Shrink(job, std::move(best), Axis::h, step, minSize), Axis::w, step, minSize));

            return Sweep(job, limits, settings, step, minSize, std::move(selection));
        }

        [[nodiscard]] std::vector<int> CollectAxisValues(const int limit, const SizeConstraint constraint)
        {
            const auto largest {FloorToConstraint(limit, constraint)};
            std::vector<int> values {};

            for (int step {1}; step <= largest; step *= 2)
            {
                values.push_back(CeilToConstraint(step, constraint));
            }

            if (largest > 0)
            {
                values.push_back(largest);
            }

            const auto IsTooLarge = [largest](const int value)
            {
                return value > largest;
            };

            std::ranges::sort(values);
            values.erase(std::ranges::unique(values).begin(), values.end());
            std::erase_if(values, IsTooLarge);
            return values;
        }
    }

    Size MakeStrip(const std::int64_t area, const SheetLimits &limits, const PackSettings &settings, const Size &minSize) noexcept
    {
        const auto side {CeilToConstraint(static_cast<int>(std::sqrt(static_cast<double>(area))), settings.constraint)};
        return {.w = limits.isFixedW ? limits.w : std::clamp(side, minSize.w, limits.w), .h = limits.h};
    }

    SheetLimits ResolveLimits(const PackSettings &settings) noexcept
    {
        SheetLimits limits
        {
            .w = settings.fixedW > 0 ? settings.fixedW : settings.maxW,
            .h = settings.fixedH > 0 ? settings.fixedH : settings.maxH,
            .isFixedW = settings.fixedW > 0,
            .isFixedH = settings.fixedH > 0
        };

        if (!settings.shouldForceSquare)
        {
            return limits;
        }

        if (limits.isFixedW != limits.isFixedH)
        {
            const auto side {limits.isFixedW ? limits.w : limits.h};
            return {.w = side, .h = side, .isFixedW = true, .isFixedH = true};
        }

        if (!limits.isFixedW)
        {
            limits.w = std::min(limits.w, limits.h);
            limits.h = limits.w;
        }

        return limits;
    }

    std::optional<SheetAttempt> FitSheet(PlanJob &job, const std::span<const Size> candidates, const SheetLimits &limits, const PackSettings &settings, const Size &minSize)
    {
        for (const auto &candidate : candidates)
        {
            if (auto found {job.Try(candidate)})
            {
                return settings.constraint == SizeConstraint::powerOfTwo
                    ? std::move(found)
                    : std::optional {Refine(job, limits, settings, minSize, std::move(*found))};
            }
        }

        return std::nullopt;
    }

    std::vector<Size> BuildCandidates(const SheetLimits &limits, const PackSettings &settings)
    {
        const auto valuesW {limits.isFixedW ? std::vector<int> {limits.w} : CollectAxisValues(limits.w, settings.constraint)};
        const auto valuesH {limits.isFixedH ? std::vector<int> {limits.h} : CollectAxisValues(limits.h, settings.constraint)};
        std::vector<Size> candidates {};

        for (const auto w : valuesW)
        {
            if (settings.shouldForceSquare)
            {
                candidates.push_back({.w = w, .h = w});
                continue;
            }

            for (const auto h : valuesH)
            {
                candidates.push_back({.w = w, .h = h});
            }
        }

        const auto ComputeSortKey = [](const Size &size)
        {
            return std::tuple(size.ComputeArea(), std::abs(size.w - size.h), size.w);
        };

        const auto IsSmaller = [&ComputeSortKey](const Size &first, const Size &second)
        {
            return ComputeSortKey(first) < ComputeSortKey(second);
        };

        std::ranges::sort(candidates, IsSmaller);
        return candidates;
    }
}
