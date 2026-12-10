#pragma once

#include "core/geometry.hpp"
#include "core/packing/packer.hpp"
#include "core/packing/placer.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

namespace pixelpack
{
    class MaxRectsPlacer final : public Placer
    {
    public:

        MaxRectsPlacer(const Size &bin, const Items &items, const Heuristic fit)
            : items {items}
            , fit {fit}
            , limit {.w = bin.w + items.padding, .h = bin.h + items.padding}
            , freeRects {Rect {.x = 0, .y = 0, .w = limit.w, .h = limit.h}}
        {}

        [[nodiscard]] std::optional<Slot> Insert(const std::size_t item) override;

    private:

        using Score = std::pair<std::int64_t, std::int64_t>;

        static void SplitAround(const Rect &freeRect, const Rect &placed, std::vector<Rect> &output);

        [[nodiscard]] int ComputeContact(const Rect &rect) const noexcept;
        [[nodiscard]] int ComputeBorderContact(const Rect &rect) const noexcept;
        [[nodiscard]] int ComputeVerticalContact(const Rect &rect, const int x) const noexcept;
        [[nodiscard]] int ComputeHorizontalContact(const Rect &rect, const int y) const noexcept;
        [[nodiscard]] bool IsRedundant(const std::size_t idx) const noexcept;
        [[nodiscard]] Score Evaluate(const Rect &freeRect, const Rect &placed) const noexcept;
        [[nodiscard]] std::optional<Slot> FindBestSlot(const std::size_t item) const noexcept;
        void Place(const Rect &placed);
        void SplitFreeRects(const Rect &placed);
        void RemoveRedundantRects();

        const Items &items;
        Heuristic fit {Heuristic::shortSide};
        Size limit {};
        std::vector<Rect> freeRects {};
        std::vector<Rect> nextRects {};
        std::vector<Rect> placedRects {};
        std::vector<std::size_t> splitIndices {};
        std::unordered_map<int, std::vector<std::size_t>> verticalEdges {};
        std::unordered_map<int, std::vector<std::size_t>> horizontalEdges {};
    };
}
