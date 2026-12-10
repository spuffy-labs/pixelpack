#pragma once

#include "core/pipeline/pipeline.hpp"
#include <imgui.h>
#include <vector>

namespace pixelpack::gui
{
    inline constexpr auto kMinAtlasZoom {0.05F};

    struct SheetFlow
    {
        float w {0.0F};
        float h {0.0F};
        std::vector<ImVec2> positions {};
    };

    [[nodiscard]] float ComputeFitZoom(const BuiltAtlas &built, const ImVec2 available, const float headerH);
    [[nodiscard]] SheetFlow LayOutSheets(const BuiltAtlas &built, const float zoom, const float availableW, const float headerH);
}
