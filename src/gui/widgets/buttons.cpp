#include "gui/widgets/theme.hpp"
#include "gui/widgets/widgets.hpp"
#include <imgui_internal.h>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kPlusHalf {6.0F};
        constexpr auto kPlusGap {8.0F};
        constexpr auto kStepGlyphHalf {5.0F};
        constexpr auto kShadowOffset {ImVec2 {2.0F, 1.5F}};
        constexpr auto kShadowAlpha {0.5F};
        constexpr auto kHintGap {14.0F};
        constexpr auto kTextButtonPadding {ImVec2 {6.0F, 4.0F}};
        constexpr auto kCrossInsetRatio {0.3F};
        constexpr auto kCheckboxExtraSize {3.0F};
        constexpr auto kCheckboxExtraSpacing {2.0F};

        [[nodiscard]] ImU32 PickStateColor(const bool isHovered, const bool isHeld, const ImU32 heldColor, const ImU32 hoveredColor, const ImU32 restColor) noexcept
        {
            return isHeld
                ? heldColor
                : isHovered ? hoveredColor : restColor;
        }

        [[nodiscard]] ImU32 ComputeInkColor(const bool isHovered, const bool isHeld, const ImU32 restColor)
        {
            return ImGui::GetColorU32(PickStateColor(isHovered, isHeld, GetColors().pink, GetColors().overprint, restColor));
        }

        [[nodiscard]] ImU32 ComputeFillColor(const bool isHovered, const bool isHeld)
        {
            return ImGui::GetColorU32(PickStateColor(isHovered, isHeld, GetColors().ink, GetColors().overprint, GetColors().pink));
        }

        [[nodiscard]] ImU32 ComputeToggleInkColor(const bool isHovered, const bool isOn)
        {
            return ImGui::GetColorU32(isOn ? GetColors().onPink : isHovered ? GetColors().overprint : GetColors().blue);
        }

        void DrawPlus(ImDrawList *const drawList, const ImVec2 center, const float half, const ImU32 color)
        {
            drawList->AddLine(ImVec2 {center.x - half, center.y}, ImVec2 {center.x + half, center.y}, color, 2.0F);
            drawList->AddLine(ImVec2 {center.x, center.y - half}, ImVec2 {center.x, center.y + half}, color, 2.0F);
        }

        void DrawToggleFrame(ImDrawList *const drawList, const ImVec2 min, const ImVec2 max, const bool isOn, const bool isHovered)
        {
            if (isOn)
            {
                drawList->AddRectFilled(min, max, ImGui::GetColorU32(isHovered ? GetColors().overprint : GetColors().pink), 3.0F);
                return;
            }

            drawList->AddRectFilled(min, max, ImGui::GetColorU32(isHovered ? GetColors().overprintTint : IM_COL32(0, 0, 0, 0)), 3.0F);
            drawList->AddRect(min, max, ImGui::GetColorU32(isHovered ? GetColors().overprint : GetColors().blue), 3.0F, ImDrawFlags_None, 1.5F);
        }
    }

    bool DrawAddFolderButton(const ImVec2 size)
    {
        const auto isPressed {ImGui::InvisibleButton("##addFolder", size)};
        const auto min {ImGui::GetItemRectMin()};
        const auto max {ImGui::GetItemRectMax()};
        auto *const drawList {ImGui::GetWindowDrawList()};

        ImGui::PushFont(GetFonts().strong, kTextSize);

        const auto textSize {ImGui::CalcTextSize("Add folder")};
        const auto contentW {2.0F * kPlusHalf + kPlusGap + textSize.x};
        const auto x {min.x + (size.x - contentW) / 2.0F};
        const auto midY {(min.y + max.y) / 2.0F};

        drawList->AddRectFilled(min, max, ComputeFillColor(ImGui::IsItemHovered(), ImGui::IsItemActive()), 3.0F);
        DrawPlus(drawList, ImVec2 {x + kPlusHalf, midY}, kPlusHalf, ImGui::GetColorU32(GetColors().onPink));
        drawList->AddText(ImVec2 {x + (2.0F * kPlusHalf + kPlusGap), midY - textSize.y / 2.0F}, ImGui::GetColorU32(GetColors().onPink), "Add folder");
        ImGui::PopFont();
        ImGui::SetItemTooltip("Add a smart folder: choose a folder with your images. Its subfolders are included.");
        return isPressed;
    }

    bool DrawPinkButton(const char *const label, const char *const hint, const ImVec2 size)
    {
        const auto isPressed {ImGui::InvisibleButton(label, size)};
        const auto min {ImGui::GetItemRectMin()};
        const auto max {ImGui::GetItemRectMax()};
        auto *const drawList {ImGui::GetWindowDrawList()};

        drawList->AddRectFilled(ImVec2 {min.x + kShadowOffset.x, min.y + kShadowOffset.y}, ImVec2 {max.x + kShadowOffset.x, max.y + kShadowOffset.y}, ImGui::GetColorU32(GetColors().blue, kShadowAlpha), 3.0F);
        drawList->AddRectFilled(min, max, ComputeFillColor(ImGui::IsItemHovered(), ImGui::IsItemActive()), 3.0F);

        ImGui::PushFont(GetFonts().heavy, kButtonTextSize);

        const auto labelSize {ImGui::CalcTextSize(label, nullptr, true)};
        const auto hintSize {ImGui::CalcTextSize(hint)};
        const auto gap {*hint ? kHintGap : 0.0F};
        const auto x {min.x + (size.x - labelSize.x - gap - hintSize.x) / 2.0F};
        const auto y {(min.y + max.y - labelSize.y) / 2.0F};

        drawList->AddText(ImVec2 {x, y}, ImGui::GetColorU32(GetColors().onPink), label, ImGui::FindRenderedTextEnd(label));
        drawList->AddText(ImVec2 {x + labelSize.x + gap, y}, ImGui::GetColorU32(GetColors().onPink), hint);
        ImGui::PopFont();
        return isPressed;
    }

    bool DrawTextButton(const char *const label)
    {
        ImGui::PushFont(GetFonts().strong, kActionTextSize);

        const auto textSize {ImGui::CalcTextSize(label, nullptr, true)};
        const auto isPressed {ImGui::InvisibleButton(label, ImVec2 {textSize.x + 2.0F * kTextButtonPadding.x, textSize.y + 2.0F * kTextButtonPadding.y})};
        const auto isHovered {ImGui::IsItemHovered()};
        const auto min {ImGui::GetItemRectMin()};
        const auto color {ComputeInkColor(isHovered, ImGui::IsItemActive(), GetColors().ink)};
        auto *const drawList {ImGui::GetWindowDrawList()};
        const auto textMin {ImVec2 {min.x + kTextButtonPadding.x, min.y + kTextButtonPadding.y}};

        drawList->AddText(textMin, color, label, ImGui::FindRenderedTextEnd(label));

        if (isHovered)
        {
            const auto y {textMin.y + textSize.y + 1.0F};
            drawList->AddLine(ImVec2 {textMin.x, y}, ImVec2 {textMin.x + textSize.x, y}, color, 2.0F);
        }

        ImGui::PopFont();
        return isPressed;
    }

    bool DrawLink(const char *const label)
    {
        const auto textSize {ImGui::CalcTextSize(label)};
        const auto isPressed {ImGui::InvisibleButton(label, textSize)};
        const auto min {ImGui::GetItemRectMin()};
        const auto color {ImGui::GetColorU32(ImGui::IsItemHovered() ? GetColors().overprint : GetColors().pinkInk)};
        auto *const drawList {ImGui::GetWindowDrawList()};

        drawList->AddText(min, color, label);
        drawList->AddLine(ImVec2 {min.x, min.y + textSize.y}, ImVec2 {min.x + textSize.x, min.y + textSize.y}, color);
        return isPressed;
    }

    bool DrawCrossButton(const char *const id, const float size)
    {
        const auto isPressed {ImGui::InvisibleButton(id, ImVec2 {size, size})};
        const auto isHovered {ImGui::IsItemHovered()};
        const auto min {ImGui::GetItemRectMin()};
        const auto max {ImGui::GetItemRectMax()};
        const auto inset {size * kCrossInsetRatio};
        const auto color {isHovered ? ImGui::GetColorU32(GetColors().onPink) : ImGui::GetColorU32(GetColors().pinkInk)};
        auto *const drawList {ImGui::GetWindowDrawList()};

        if (isHovered)
        {
            drawList->AddRectFilled(min, max, ImGui::GetColorU32(GetColors().pinkInk), 3.0F);
        }

        drawList->AddLine(ImVec2 {min.x + inset, min.y + inset}, ImVec2 {max.x - inset, max.y - inset}, color, 2.0F);
        drawList->AddLine(ImVec2 {max.x - inset, min.y + inset}, ImVec2 {min.x + inset, max.y - inset}, color, 2.0F);
        return isPressed;
    }

    bool DrawStepButton(const char *const id, const bool isPlus, const ImVec2 size)
    {
        const auto isPressed {ImGui::InvisibleButton(id, size)};
        const auto isHovered {ImGui::IsItemHovered()};
        const auto isHeld {ImGui::IsItemActive()};
        const auto min {ImGui::GetItemRectMin()};
        const auto max {ImGui::GetItemRectMax()};
        const auto center {ImVec2 {(min.x + max.x) / 2.0F, (min.y + max.y) / 2.0F}};
        const auto color {ComputeInkColor(isHovered, isHeld, GetColors().blue)};
        const auto fill {PickStateColor(isHovered, isHeld, GetColors().pinkTint, GetColors().overprintTint, IM_COL32(0, 0, 0, 0))};
        auto *const drawList {ImGui::GetWindowDrawList()};

        drawList->AddRectFilled(min, max, ImGui::GetColorU32(fill), 3.0F);
        drawList->AddRect(min, max, ImGui::GetColorU32(GetColors().blue), 3.0F);
        isPlus ? DrawPlus(drawList, center, kStepGlyphHalf, color) : drawList->AddLine(ImVec2 {center.x - kStepGlyphHalf, center.y}, ImVec2 {center.x + kStepGlyphHalf, center.y}, color, 2.0F);
        return isPressed;
    }

    bool DrawGlyphToggle(const char *const id, const ImVec2 size, bool &isOn, const GlyphDrawer DrawGlyph)
    {
        const auto isPressed {ImGui::InvisibleButton(id, size)};
        const auto isHovered {ImGui::IsItemHovered()};
        const auto min {ImGui::GetItemRectMin()};
        const auto max {ImGui::GetItemRectMax()};
        auto *const drawList {ImGui::GetWindowDrawList()};

        if (isPressed)
        {
            isOn = !isOn;
        }

        DrawToggleFrame(drawList, min, max, isOn, isHovered);
        DrawGlyph(drawList, ImVec2 {(min.x + max.x) / 2.0F, (min.y + max.y) / 2.0F}, isOn, ComputeToggleInkColor(isHovered, isOn));
        return isPressed;
    }

    bool DrawInkCheckbox(const char *const label, bool &isChecked)
    {
        const auto box {ImGui::GetFontSize() + kCheckboxExtraSize};
        const auto height {ImGui::GetFrameHeight()};
        const auto spacing {ImGui::GetStyle().ItemInnerSpacing.x + kCheckboxExtraSpacing};
        const auto labelSize {ImGui::CalcTextSize(label, nullptr, true)};
        const auto isPressed {ImGui::InvisibleButton(label, ImVec2 {box + spacing + labelSize.x, height})};
        const auto isHovered {ImGui::IsItemHovered()};
        const auto min {ImGui::GetItemRectMin()};
        const auto boxMin {ImVec2 {min.x, min.y + (height - box) / 2.0F}};
        const auto boxMax {ImVec2 {boxMin.x + box, boxMin.y + box}};
        auto *const drawList {ImGui::GetWindowDrawList()};

        if (isPressed)
        {
            isChecked = !isChecked;
        }

        DrawToggleFrame(drawList, boxMin, boxMax, isChecked, isHovered);

        if (isChecked)
        {
            const ImVec2 points[] {{boxMin.x + box * 0.22F, boxMin.y + box * 0.52F}, {boxMin.x + box * 0.42F, boxMin.y + box * 0.72F}, {boxMin.x + box * 0.79F, boxMin.y + box * 0.29F}};
            drawList->AddPolyline(points, 3, ImGui::GetColorU32(GetColors().onPink), ImDrawFlags_None, 2.2F);
        }

        drawList->AddText(ImVec2 {boxMax.x + spacing, min.y + (height - labelSize.y) / 2.0F}, ImGui::GetColorU32(ImGuiCol_Text), label, ImGui::FindRenderedTextEnd(label));
        return isPressed;
    }
}
