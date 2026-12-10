#include "gui/panels/sheet_layout.hpp"

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kSheetGap {16.0F};
        constexpr auto kFitSearchSteps {24};
    }

    float ComputeFitZoom(const BuiltAtlas &built, const ImVec2 available, const float headerH)
    {
        const auto Fits = [&](const float zoom)
        {
            const auto flow {LayOutSheets(built, zoom, available.x, headerH)};
            return flow.w <= available.x && flow.h <= available.y;
        };

        if (Fits(1.0F))
        {
            return 1.0F;
        }

        auto fittingZoom {kMinAtlasZoom};
        auto overflowingZoom {1.0F};

        for (int step {0}; step < kFitSearchSteps; ++step)
        {
            const auto middleZoom {(fittingZoom + overflowingZoom) / 2.0F};

            (Fits(middleZoom) ? fittingZoom : overflowingZoom) = middleZoom;
        }

        return fittingZoom;
    }

    SheetFlow LayOutSheets(const BuiltAtlas &built, const float zoom, const float availableW, const float headerH)
    {
        SheetFlow flow {};
        auto x {0.0F};
        auto y {0.0F};
        auto rowH {0.0F};

        for (const auto &image : built.images)
        {
            const auto w {static_cast<float>(image.w) * zoom};
            const auto h {static_cast<float>(image.h) * zoom + headerH};

            if (x > 0.0F && x + w > availableW)
            {
                x = 0.0F;
                y += rowH + kSheetGap;
                rowH = 0.0F;
            }

            flow.positions.push_back({x, y});
            flow.w = std::max(flow.w, x + w);
            x += w + kSheetGap;
            rowH = std::max(rowH, h);
        }

        flow.h = y + rowH;
        return flow;
    }
}
