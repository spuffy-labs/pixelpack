#include "core/packing/max_rects_placer.hpp"
#include <limits>
#include <utility>

namespace pixelpack
{
    namespace
    {
        [[nodiscard]] int ComputeOverlap(const int lhsStart, const int lhsEnd, const int rhsStart, const int rhsEnd) noexcept
        {
            return std::max(0, std::min(lhsEnd, rhsEnd) - std::max(lhsStart, rhsStart));
        }

        [[nodiscard]] bool Intersects(const Rect &lhs, const Rect &rhs) noexcept
        {
            return lhs.x < rhs.x + rhs.w && rhs.x < lhs.x + lhs.w
                && lhs.y < rhs.y + rhs.h && rhs.y < lhs.y + lhs.h;
        }

        [[nodiscard]] bool Contains(const Rect &outer, const Rect &inner) noexcept
        {
            return inner.x >= outer.x && inner.y >= outer.y
                && inner.x + inner.w <= outer.x + outer.w
                && inner.y + inner.h <= outer.y + outer.h;
        }
    }

    std::optional<Slot> MaxRectsPlacer::Insert(const std::size_t item)
    {
        const auto best {FindBestSlot(item)};

        if (best)
        {
            Place({.x = best->rect.x, .y = best->rect.y, .w = best->rect.w + items.padding, .h = best->rect.h + items.padding});
        }

        return best;
    }

    void MaxRectsPlacer::SplitAround(const Rect &freeRect, const Rect &placed, std::vector<Rect> &output)
    {
        const auto freeRight {freeRect.x + freeRect.w};
        const auto freeBottom {freeRect.y + freeRect.h};
        const auto placedRight {placed.x + placed.w};
        const auto placedBottom {placed.y + placed.h};

        if (placed.x > freeRect.x)
        {
            output.push_back({.x = freeRect.x, .y = freeRect.y, .w = placed.x - freeRect.x, .h = freeRect.h});
        }

        if (placedRight < freeRight)
        {
            output.push_back({.x = placedRight, .y = freeRect.y, .w = freeRight - placedRight, .h = freeRect.h});
        }

        if (placed.y > freeRect.y)
        {
            output.push_back({.x = freeRect.x, .y = freeRect.y, .w = freeRect.w, .h = placed.y - freeRect.y});
        }

        if (placedBottom < freeBottom)
        {
            output.push_back({.x = freeRect.x, .y = placedBottom, .w = freeRect.w, .h = freeBottom - placedBottom});
        }
    }

    int MaxRectsPlacer::ComputeContact(const Rect &rect) const noexcept
    {
        return ComputeBorderContact(rect)
            + ComputeVerticalContact(rect, rect.x)
            + ComputeVerticalContact(rect, rect.x + rect.w)
            + ComputeHorizontalContact(rect, rect.y)
            + ComputeHorizontalContact(rect, rect.y + rect.h);
    }

    int MaxRectsPlacer::ComputeBorderContact(const Rect &rect) const noexcept
    {
        return (rect.x == 0 ? rect.h : 0)
            + (rect.x + rect.w == limit.w ? rect.h : 0)
            + (rect.y == 0 ? rect.w : 0)
            + (rect.y + rect.h == limit.h ? rect.w : 0);
    }

    int MaxRectsPlacer::ComputeVerticalContact(const Rect &rect, const int x) const noexcept
    {
        const auto found {verticalEdges.find(x)};

        if (found == verticalEdges.end())
        {
            return 0;
        }

        auto contact {0};

        for (const auto idx : found->second)
        {
            const auto &other {placedRects[idx]};
            contact += ComputeOverlap(rect.y, rect.y + rect.h, other.y, other.y + other.h);
        }

        return contact;
    }

    int MaxRectsPlacer::ComputeHorizontalContact(const Rect &rect, const int y) const noexcept
    {
        const auto found {horizontalEdges.find(y)};

        if (found == horizontalEdges.end())
        {
            return 0;
        }

        auto contact {0};

        for (const auto idx : found->second)
        {
            const auto &other {placedRects[idx]};
            contact += ComputeOverlap(rect.x, rect.x + rect.w, other.x, other.x + other.w);
        }

        return contact;
    }

    bool MaxRectsPlacer::IsRedundant(const std::size_t idx) const noexcept
    {
        const auto &candidate {freeRects[idx]};

        for (std::size_t other {0}; other < freeRects.size(); ++other)
        {
            const auto isDuplicateKept {freeRects[other] == candidate && other > idx};

            if (other != idx && !isDuplicateKept && Contains(freeRects[other], candidate))
            {
                return true;
            }
        }

        return false;
    }

    MaxRectsPlacer::Score MaxRectsPlacer::Evaluate(const Rect &freeRect, const Rect &placed) const noexcept
    {
        const auto leftoverWidth {freeRect.w - placed.w};
        const auto leftoverHeight {freeRect.h - placed.h};
        const auto shortSide {std::min(leftoverWidth, leftoverHeight)};
        const auto longSide {std::max(leftoverWidth, leftoverHeight)};

        switch (fit)
        {
        case Heuristic::longSide: return {longSide, shortSide};
        case Heuristic::area: return {std::int64_t {freeRect.w} * freeRect.h - std::int64_t {placed.w} * placed.h, shortSide};
        case Heuristic::bottomLeft: return {placed.y + placed.h, placed.x};
        case Heuristic::contactPoint: return {-ComputeContact(placed), shortSide};
        case Heuristic::best: return {shortSide, longSide};
        case Heuristic::shortSide: return {shortSide, longSide};
        }

        std::unreachable();
    }

    std::optional<Slot> MaxRectsPlacer::FindBestSlot(const std::size_t item) const noexcept
    {
        const auto &size {items.sizes[item]};
        std::optional<Slot> best {};
        Score bestScore {std::numeric_limits<std::int64_t>::max(), std::numeric_limits<std::int64_t>::max()};

        for (const auto isRotated : {false, true})
        {
            if (isRotated && !items.CanRotate(item))
            {
                continue;
            }

            const auto real {OrientSize(size, isRotated)};
            const Size inflated {.w = real.w + items.padding, .h = real.h + items.padding};

            for (const Rect &freeRect : freeRects)
            {
                if (inflated.w > freeRect.w || inflated.h > freeRect.h)
                {
                    continue;
                }

                const auto score {Evaluate(freeRect, {.x = freeRect.x, .y = freeRect.y, .w = inflated.w, .h = inflated.h})};

                if (score >= bestScore)
                {
                    continue;
                }

                best = Slot {.isRotated = isRotated, .rect = {.x = freeRect.x, .y = freeRect.y, .w = real.w, .h = real.h}};
                bestScore = score;
            }
        }

        return best;
    }

    void MaxRectsPlacer::Place(const Rect &placed)
    {
        placedRects.push_back(placed);

        if (fit == Heuristic::contactPoint)
        {
            const auto idx {placedRects.size() - 1};
            verticalEdges[placed.x].push_back(idx);
            verticalEdges[placed.x + placed.w].push_back(idx);
            horizontalEdges[placed.y].push_back(idx);
            horizontalEdges[placed.y + placed.h].push_back(idx);
        }

        SplitFreeRects(placed);
        RemoveRedundantRects();
    }

    void MaxRectsPlacer::SplitFreeRects(const Rect &placed)
    {
        nextRects.clear();
        splitIndices.clear();

        for (const Rect &freeRect : freeRects)
        {
            if (!Intersects(freeRect, placed))
            {
                nextRects.push_back(freeRect);
                continue;
            }

            const auto first {nextRects.size()};
            SplitAround(freeRect, placed, nextRects);

            for (auto idx {first}; idx < nextRects.size(); ++idx)
            {
                splitIndices.push_back(idx);
            }
        }

        std::swap(freeRects, nextRects);
    }

    void MaxRectsPlacer::RemoveRedundantRects()
    {
        const auto IsKept = [this](const std::size_t idx)
        {
            return !IsRedundant(idx);
        };

        std::erase_if(splitIndices, IsKept);

        if (splitIndices.empty())
        {
            return;
        }

        auto redundant {splitIndices.cbegin()};
        nextRects.clear();

        for (std::size_t idx {0}; idx < freeRects.size(); ++idx)
        {
            if (redundant != splitIndices.cend() && *redundant == idx)
            {
                ++redundant;
                continue;
            }

            nextRects.push_back(freeRects[idx]);
        }

        std::swap(freeRects, nextRects);
    }
}
