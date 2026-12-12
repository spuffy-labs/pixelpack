#include "gui/widgets/widgets.hpp"

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kGlyphWidth {16.0F};
        constexpr auto kGlyphHeight {13.0F};
        constexpr auto kGlyphGap {8.0F};
        constexpr auto kFileGlyphOffset {ImVec2 {2.0F, -1.0F}};
        constexpr auto kLinkHalfWidth {3.5F};
        constexpr auto kLinkHeight {9.0F};
        constexpr auto kLinkRounding {3.0F};
        constexpr auto kLinkJoinedGap {1.0F};
        constexpr auto kLinkBrokenGap {3.5F};
        constexpr auto kLinkPinHalf {3.0F};
        constexpr auto kLinkThickness {1.6F};
    }

    void DrawFolderGlyph(ImDrawList *const drawList, const ImVec2 min, const ImU32 color)
    {
        drawList->AddRectFilled(min, ImVec2 {min.x + 7.0F, min.y + 3.0F}, color, 1.0F);
        drawList->AddRectFilled(ImVec2 {min.x, min.y + 2.0F}, ImVec2 {min.x + kGlyphWidth, min.y + kGlyphHeight}, color, 1.5F);
    }

    void DrawFileGlyph(ImDrawList *const drawList, const ImVec2 min, const ImU32 color)
    {
        const auto max {ImVec2 {min.x + 12.0F, min.y + 15.0F}};

        drawList->AddRect(min, max, color, 0.0F, ImDrawFlags_None, 1.4F);
        drawList->AddCircleFilled(ImVec2 {min.x + 8.0F, min.y + 4.5F}, 1.5F, color);
        drawList->AddTriangleFilled(ImVec2 {min.x + 2.0F, max.y - 2.5F}, ImVec2 {min.x + 5.5F, min.y + 7.5F}, ImVec2 {min.x + 9.0F, max.y - 2.5F}, color);
    }

    void DrawChevron(ImDrawList *const drawList, const ImVec2 center, const float size, const bool isOpen, const ImU32 color)
    {
        if (isOpen)
        {
            drawList->AddTriangleFilled(ImVec2 {center.x - size, center.y - size * 0.55F}, ImVec2 {center.x + size, center.y - size * 0.55F}, ImVec2 {center.x, center.y + size * 0.65F}, color);
            return;
        }

        drawList->AddTriangleFilled(ImVec2 {center.x - size * 0.55F, center.y - size}, ImVec2 {center.x + size * 0.65F, center.y}, ImVec2 {center.x - size * 0.55F, center.y + size}, color);
    }

    void DrawLinkGlyph(ImDrawList *const drawList, const ImVec2 center, const bool isLinked, const ImU32 color)
    {
        const auto gap {isLinked ? kLinkJoinedGap : kLinkBrokenGap};
        const auto left {center.x - kLinkHalfWidth};
        const auto right {center.x + kLinkHalfWidth};

        drawList->AddRect(ImVec2 {left, center.y - gap - kLinkHeight}, ImVec2 {right, center.y - gap}, color, kLinkRounding, ImDrawFlags_None, kLinkThickness);
        drawList->AddRect(ImVec2 {left, center.y + gap}, ImVec2 {right, center.y + gap + kLinkHeight}, color, kLinkRounding, ImDrawFlags_None, kLinkThickness);

        if (isLinked)
        {
            drawList->AddLine(ImVec2 {center.x, center.y - kLinkPinHalf}, ImVec2 {center.x, center.y + kLinkPinHalf}, color, kLinkThickness);
        }
    }

    void DrawTreeLabel(const char *const text, const bool isFolder, const ImU32 glyphColor)
    {
        auto *const drawList {ImGui::GetWindowDrawList()};
        const auto min {ImGui::GetItemRectMin()};
        const auto height {ImGui::GetItemRectSize().y};
        const auto x {min.x + ImGui::GetTreeNodeToLabelSpacing()};
        const auto glyph {ImVec2 {x, min.y + (height - kGlyphHeight) / 2.0F}};

        isFolder ? DrawFolderGlyph(drawList, glyph, glyphColor) : DrawFileGlyph(drawList, ImVec2 {glyph.x + kFileGlyphOffset.x, glyph.y + kFileGlyphOffset.y}, glyphColor);
        drawList->AddText(ImVec2 {x + kGlyphWidth + kGlyphGap, min.y + (height - ImGui::GetFontSize()) / 2.0F}, ImGui::GetColorU32(ImGuiCol_Text), text);
    }
}
