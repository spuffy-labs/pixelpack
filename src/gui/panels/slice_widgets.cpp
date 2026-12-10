#include "gui/panels/slice_widgets.hpp"
#include "gui/widgets/theme.hpp"
#include <algorithm>
#include <cmath>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kMinZoom {0.05F};
        constexpr auto kControlExtraHeight {4.0F};
        constexpr auto kToolbarStyleVarCount {2};

        [[nodiscard]] float ComputeCaptionHeight()
        {
            ImGui::PushFont(GetFonts().body, kSmallTextSize + 1.0F);
            const auto height {ImGui::GetTextLineHeight()};
            ImGui::PopFont();
            return height;
        }
    }

    float ComputeFitZoom(const ImVec2 space, const int w, const int h, const float maxZoom) noexcept
    {
        const auto fit {std::min(space.x / static_cast<float>(w), space.y / static_cast<float>(h))};
        return std::clamp(fit >= 1.0F ? std::floor(fit) : fit, kMinZoom, std::max(kMinZoom, maxZoom));
    }

    float ComputeToolbarHeight()
    {
        return ImGui::GetFrameHeight() + kControlExtraHeight;
    }

    ImRect DrawCaption(const ImRect &area, const std::string &text)
    {
        DrawCaptionText(area, text);
        return {ImVec2 {area.Min.x, area.Min.y + ComputeCaptionHeight() + kCaptionGap}, area.Max};
    }

    void DrawCaptionText(const ImRect &area, const std::string &text)
    {
        ImGui::PushFont(GetFonts().body, kSmallTextSize + 1.0F);
        ImGui::PushStyleColor(ImGuiCol_Text, GetColors().mutedInk);
        ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), area.Min, ImVec2 {area.Max.x, area.Min.y + ImGui::GetTextLineHeight()}, area.Max.x, text.c_str(), nullptr, nullptr);
        ImGui::PopStyleColor();
        ImGui::PopFont();
    }

    void DrawPaddingBox(ImDrawList *const drawList, const ImVec2 min, const ImVec2 max, const Insets &padding, const float zoom)
    {
        if (padding == Insets {})
        {
            return;
        }

        const auto boxMin {ImVec2 {min.x + static_cast<float>(padding.left) * zoom, min.y + static_cast<float>(padding.top) * zoom}};
        const auto boxMax {ImVec2 {max.x - static_cast<float>(padding.right) * zoom, max.y - static_cast<float>(padding.bottom) * zoom}};
        drawList->AddRect(boxMin, boxMax, ImGui::GetColorU32(GetColors().overprint), 0.0F, ImDrawFlags_None, 1.5F);
    }

    void BeginToolbar(const float height)
    {
        ImGui::PushFont(GetFonts().strong, kTextSize);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2 {-1.0F, 0.0F});
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2 {kControlPaddingX, (height - ImGui::GetFontSize()) / 2.0F});
    }

    void EndToolbar()
    {
        ImGui::PopStyleVar(kToolbarStyleVarCount);
        ImGui::PopFont();
    }
}
