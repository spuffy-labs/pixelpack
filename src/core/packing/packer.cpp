#include "core/packing/packer.hpp"
#include "core/packing/ordering.hpp"
#include "core/packing/size_search.hpp"
#include <numeric>

namespace pixelpack
{
    namespace
    {
        [[nodiscard]] bool CanRotateSprites(const PackSettings &settings) noexcept
        {
            return settings.canRotate && settings.method != PlacingMethod::grid;
        }

        [[nodiscard]] Items MakeItems(const std::span<const Size> sizes, const PackSettings &settings, const std::span<const std::vector<Point>> hulls, const std::vector<bool> &upright)
        {
            Items items {.padding = settings.padding, .canRotate = CanRotateSprites(settings), .sizes = {sizes.begin(), sizes.end()}, .upright = upright};

            if (settings.method != PlacingMethod::polygon || (!hulls.empty() && hulls.size() != sizes.size()))
            {
                return items;
            }

            for (std::size_t idx {0}; idx < sizes.size(); ++idx)
            {
                items.profiles.push_back(MakeProfiles(hulls.empty() ? std::vector<Point> {} : hulls[idx], sizes[idx]));
            }

            return items;
        }

        [[nodiscard]] Size ComputeMinSize(const Items &items, const int border) noexcept
        {
            Size minSize {};

            for (std::size_t idx {0}; idx < items.sizes.size(); ++idx)
            {
                const auto &size {items.sizes[idx]};
                const auto canRotate {items.CanRotate(idx)};
                const auto smallSide {std::min(size.w, size.h)};

                minSize = {.w = std::max(minSize.w, canRotate ? smallSide : size.w), .h = std::max(minSize.h, canRotate ? smallSide : size.h)};
            }

            return {.w = minSize.w + border, .h = minSize.h + border};
        }

        [[nodiscard]] std::optional<std::string> FindSettingsError(const PackSettings &settings)
        {
            if (settings.maxW <= 0 || settings.maxW > kMaxSupportedAtlasSize || settings.maxH <= 0 || settings.maxH > kMaxSupportedAtlasSize)
            {
                return std::format("the maximum size must be between 1 and {}", kMaxSupportedAtlasSize);
            }

            if (settings.fixedW < 0 || settings.fixedW > kMaxSupportedAtlasSize || settings.fixedH < 0 || settings.fixedH > kMaxSupportedAtlasSize)
            {
                return std::format("the fixed size must be between 1 and {}", kMaxSupportedAtlasSize);
            }

            if (settings.padding < 0 || settings.borderPadding < 0)
            {
                return "padding must not be negative";
            }

            if (settings.shouldForceSquare && settings.fixedW > 0 && settings.fixedH > 0 && settings.fixedW != settings.fixedH)
            {
                return std::format("the fixed size {}x{} is not square", settings.fixedW, settings.fixedH);
            }

            return std::nullopt;
        }

        [[nodiscard]] std::optional<std::string> FindSpriteError(const Items &items, const PackSettings &settings)
        {
            const auto border {2 * settings.borderPadding};
            const auto limits {ResolveLimits(settings)};

            if (limits.w <= border || limits.h <= border)
            {
                return std::format("the border padding does not leave room in {}x{}", limits.w, limits.h);
            }

            for (std::size_t idx {0}; idx < items.sizes.size(); ++idx)
            {
                const auto &size {items.sizes[idx]};

                if (size.w <= 0 || size.h <= 0)
                {
                    return std::format("sprite {} has an invalid size {}x{}", idx, size.w, size.h);
                }

                const auto canFit {size.w <= limits.w - border && size.h <= limits.h - border};
                const auto canFitRotated {items.CanRotate(idx) && size.h <= limits.w - border && size.w <= limits.h - border};

                if (!canFit && !canFitRotated)
                {
                    return std::format("sprite {} ({}x{}) exceeds the atlas size {}x{}", idx, size.w, size.h, limits.w - border, limits.h - border);
                }
            }

            return std::nullopt;
        }

        [[nodiscard]] std::optional<std::string> FindInputError(const Items &items, const PackSettings &settings, const std::size_t hullCount)
        {
            if (items.sizes.empty())
            {
                return "no sprites to pack";
            }

            if (auto error {FindSettingsError(settings)})
            {
                return error;
            }

            if (hullCount != 0 && hullCount != items.sizes.size())
            {
                return "the outline count does not match the sprite count";
            }

            if (!items.upright.empty() && items.upright.size() != items.sizes.size())
            {
                return "the upright flag count does not match the sprite count";
            }

            return FindSpriteError(items, settings);
        }

        [[nodiscard]] std::optional<SheetAttempt> FitTakenSprites(const Items &items, const PackSettings &settings, const std::vector<std::size_t> &taken, const std::span<const Size> inflated, const SheetLimits &limits, const std::span<const Size> candidates, const Size &minSize, const std::stop_token stop)
        {
            const auto lowerBound {ComputeLowerBound(items, settings.method, taken)};
            PlanJob job {lowerBound, settings.borderPadding, items, settings.method, MakePlans(settings, taken, inflated), stop};

            job.Rank(MakeStrip(lowerBound, limits, settings, minSize), GetSearchEffort(settings.mode).planCount);
            return FitSheet(job, candidates, limits, settings, minSize);
        }

        [[nodiscard]] std::vector<Size> InflateSizes(const std::span<const Size> sizes, const int padding)
        {
            std::vector<Size> inflated {};

            for (const auto &size : sizes)
            {
                inflated.push_back({.w = size.w + padding, .h = size.h + padding});
            }

            return inflated;
        }

        [[nodiscard]] std::vector<std::size_t> TakeNextSheet(std::vector<std::size_t> &remaining, const Items &items, const PackSettings &settings, const Size &inner)
        {
            if (!settings.canMultipack)
            {
                return std::exchange(remaining, {});
            }

            const auto placer {MakePlacer(settings.method, inner, items, settings.heuristic)};
            std::vector<std::size_t> taken {};
            std::vector<std::size_t> left {};

            for (const auto idx : remaining)
            {
                placer->Insert(idx) ? taken.push_back(idx) : left.push_back(idx);
            }

            remaining = std::move(left);
            return taken;
        }

        void AddSheet(PackResult &result, const SheetAttempt &sheet, const std::span<const std::size_t> taken)
        {
            for (const auto idx : taken)
            {
                result.placements[idx] = {.sheet = result.sheets.size(), .isRotated = sheet.slots[idx].isRotated, .rect = sheet.slots[idx].rect};
            }

            result.sheets.push_back({.w = sheet.size.w, .h = sheet.size.h});
        }
    }

    std::string_view GetSizeConstraintName(const SizeConstraint constraint) noexcept
    {
        return FindOption(kSizeConstraints, constraint).name;
    }

    std::string_view GetPlacingMethodName(const PlacingMethod method) noexcept
    {
        return FindOption(kPlacingMethods, method).name;
    }

    std::string_view GetPackModeName(const PackMode mode) noexcept
    {
        return FindOption(kPackModes, mode).name;
    }

    std::string_view GetHeuristicName(const Heuristic heuristic) noexcept
    {
        return FindOption(kHeuristics, heuristic).name;
    }

    std::expected<SizeConstraint, std::string> ParseSizeConstraint(const std::string_view name)
    {
        return ParseOption(kSizeConstraints, name, "size constraint");
    }

    std::expected<PlacingMethod, std::string> ParsePlacingMethod(const std::string_view name)
    {
        return ParseOption(kPlacingMethods, name, "placing method");
    }

    std::expected<PackMode, std::string> ParsePackMode(const std::string_view name)
    {
        return ParseOption(kPackModes, name, "pack mode");
    }

    std::expected<Heuristic, std::string> ParseHeuristic(const std::string_view name)
    {
        return ParseOption(kHeuristics, name, "heuristic");
    }

    std::expected<PackResult, std::string> Pack(const std::span<const Size> sizes, const PackSettings &settings, const std::span<const std::vector<Point>> hulls, const std::vector<bool> &upright, const std::stop_token stop)
    {
        const auto items {MakeItems(sizes, settings, hulls, upright)};

        if (const auto error {FindInputError(items, settings, hulls.size())})
        {
            return std::unexpected(*error);
        }

        const auto border {2 * settings.borderPadding};
        const auto inflated {InflateSizes(sizes, settings.padding)};
        const auto minSize {ComputeMinSize(items, border)};
        const auto limits {ResolveLimits(settings)};
        const auto candidates {BuildCandidates(limits, settings)};
        const auto fitError {std::format("sprites do not fit in {}x{}", limits.w, limits.h)};

        if (candidates.empty())
        {
            return std::unexpected(fitError);
        }

        const Size largestInner {.w = candidates.back().w - border, .h = candidates.back().h - border};

        if (settings.canMultipack && (largestInner.w <= 0 || largestInner.h <= 0))
        {
            return std::unexpected(fitError);
        }

        std::vector<std::size_t> indices(sizes.size());
        std::iota(indices.begin(), indices.end(), std::size_t {0});

        auto remaining {OrderIndices(GetDefaultSortOrder(settings.method), std::move(indices), inflated)};
        PackResult result {.placements = std::vector<Placement>(sizes.size())};

        while (!remaining.empty())
        {
            const auto taken {TakeNextSheet(remaining, items, settings, largestInner)};

            if (taken.empty())
            {
                return std::unexpected(fitError);
            }

            const auto sheet {FitTakenSprites(items, settings, taken, inflated, limits, candidates, minSize, stop)};

            if (stop.stop_requested())
            {
                return std::unexpected(std::string {kCancelled});
            }

            if (!sheet)
            {
                return std::unexpected(fitError);
            }

            AddSheet(result, *sheet, taken);
        }

        return result;
    }
}
