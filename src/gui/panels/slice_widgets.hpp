#pragma once

#include "core/image/nine_slice.hpp"
#include <imgui.h>
#include <imgui_internal.h>
#include <string>

namespace pixelpack::gui
{
    inline constexpr auto kCaptionGap {10.0F};
    inline constexpr auto kControlPaddingX {10.0F};

    [[nodiscard]] float ComputeFitZoom(const ImVec2 space, const int w, const int h, const float maxZoom) noexcept;
    [[nodiscard]] float ComputeToolbarHeight();
    [[nodiscard]] ImRect DrawCaption(const ImRect &area, const std::string &text);
    void DrawCaptionText(const ImRect &area, const std::string &text);
    void DrawPaddingBox(ImDrawList *const drawList, const ImVec2 min, const ImVec2 max, const Insets &padding, const float zoom);
    void BeginToolbar(const float height);
    void EndToolbar();
}
