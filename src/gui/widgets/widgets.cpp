#include "gui/widgets/widgets.hpp"
#include "gui/widgets/theme.hpp"
#include <imgui_internal.h>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <numbers>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kComboChevronSize {5.0F};
        constexpr auto kMutedAlpha {0.55F};
        constexpr auto kComboChevronInset {2.0F};
        constexpr auto kSectionHeight {38.0F};
        constexpr auto kSectionChevronInset {8.0F};
        constexpr auto kSectionChevronSize {6.5F};
        constexpr auto kSectionLabelInset {26.0F};
        constexpr auto kSectionRuleOffset {4.0F};
        constexpr auto kSpinnerSegments {32};
        constexpr auto kSpinnerArc {1.5F * std::numbers::pi_v<float>};
        constexpr auto kSpinnerTurnsPerSecond {1.2F};
        constexpr auto kTile {8.0F};
        constexpr auto kEmptyStateMargin {40.0F};
        constexpr auto kEmptyStateMaxWidth {420.0F};
        constexpr auto kEmptyStateTopRatio {0.36F};
        constexpr auto kFieldLabelRatio {0.46F};
        constexpr auto kFieldLabelGap {10.0F};
        constexpr auto kFieldLinkSize {ImVec2 {18.0F, 30.0F}};

        [[nodiscard]] ImU32 ComputeSectionChevronColor(const bool isHovered, const bool isOpen) noexcept
        {
            return isHovered
                ? GetColors().overprint
                : isOpen ? GetColors().pinkInk : GetColors().blue;
        }

        [[nodiscard]] float ComputeFieldLabelWidth()
        {
            return std::floor(ImGui::GetContentRegionAvail().x * kFieldLabelRatio);
        }

        [[nodiscard]] constexpr float ComputeFieldTextLimit(const float labelW) noexcept
        {
            return labelW - kFieldLabelGap;
        }

        void PushFieldLabelFont()
        {
            ImGui::PushFont(GetFonts().strong, kTextSize);
        }

        [[nodiscard]] ImVec2 MeasureFieldLabel(const char *const label, const float labelW)
        {
            PushFieldLabelFont();

            const auto size {ImGui::CalcTextSize(label, nullptr, false, ComputeFieldTextLimit(labelW))};

            ImGui::PopFont();
            return size;
        }
    }

    bool BeginInkCombo(const char *const id, const char *const preview)
    {
        const auto min {ImGui::GetCursorScreenPos()};
        const auto width {ImGui::CalcItemWidth()};
        const auto height {ImGui::GetFrameHeight()};
        const auto center {ImVec2 {min.x + width - height / 2.0F - kComboChevronInset, min.y + height / 2.0F}};
        const auto isHovered {ImGui::IsMouseHoveringRect(min, ImVec2 {min.x + width, min.y + height}) && ImGui::IsWindowHovered()};
        const auto padding {ImGui::GetStyle().FramePadding};
        const auto textMin {ImVec2 {min.x + padding.x, min.y + padding.y}};
        const auto clipMax {ImVec2 {center.x - height / 2.0F, min.y + height}};
        auto *const drawList {ImGui::GetWindowDrawList()};

        DrawChevron(drawList, center, kComboChevronSize, true, ImGui::GetColorU32(isHovered ? GetColors().overprint : GetColors().blue));
        ImGui::RenderTextEllipsis(drawList, textMin, clipMax, clipMax.x, preview, nullptr, nullptr);
        return ImGui::BeginCombo(id, "", ImGuiComboFlags_NoArrowButton);
    }

    bool DrawComboItem(const char *const label, const bool isSelected)
    {
        const auto isClicked {ImGui::Selectable(label, isSelected)};

        if (isSelected)
        {
            ImGui::SetItemDefaultFocus();
        }

        return isClicked;
    }

    bool BeginSection(const char *const label, const bool isOpenByDefault)
    {
        auto *const storage {ImGui::GetStateStorage()};
        const auto id {ImGui::GetID(label)};
        auto isOpen {storage->GetBool(id, isOpenByDefault)};
        const auto width {ImGui::GetContentRegionAvail().x};

        if (ImGui::InvisibleButton(label, ImVec2 {width, kSectionHeight}))
        {
            isOpen = !isOpen;
            storage->SetBool(id, isOpen);
        }

        const auto isHovered {ImGui::IsItemHovered()};
        const auto min {ImGui::GetItemRectMin()};
        const auto midY {min.y + kSectionHeight / 2.0F};
        auto *const drawList {ImGui::GetWindowDrawList()};

        if (isHovered)
        {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            drawList->AddRectFilled(min, ImGui::GetItemRectMax(), ImGui::GetColorU32(GetColors().overprintTint), 3.0F);
        }

        DrawChevron(drawList, ImVec2 {min.x + kSectionChevronInset, midY}, kSectionChevronSize, isOpen, ImGui::GetColorU32(ComputeSectionChevronColor(isHovered, isOpen)));
        ImGui::PushFont(GetFonts().heavy, kSectionSize);
        drawList->AddText(ImVec2 {min.x + kSectionLabelInset, midY - ImGui::GetFontSize() / 2.0F - 1.0F}, ImGui::GetColorU32(isHovered ? GetColors().overprint : GetColors().blue), label, ImGui::FindRenderedTextEnd(label));
        ImGui::PopFont();

        return isOpen;
    }

    bool EndLinkedFields(const char *const id, const char *const firstLabel, const char *const secondLabel, bool &isLinked)
    {
        ImGui::EndGroup();

        const auto rows {ImRect {ImGui::GetItemRectMin(), ImGui::GetItemRectMax()}};
        const auto cursor {ImGui::GetCursorScreenPos()};
        const auto labelW {ComputeFieldLabelWidth()};
        const auto textW {std::max(MeasureFieldLabel(firstLabel, labelW).x, MeasureFieldLabel(secondLabel, labelW).x)};
        const auto size {ImVec2 {std::min(kFieldLinkSize.x, labelW - textW), kFieldLinkSize.y}};
        const auto center {ImVec2 {rows.Min.x + (textW + labelW) / 2.0F, rows.GetCenter().y}};

        ImGui::SetCursorScreenPos(ImVec2 {center.x - size.x / 2.0F, center.y - size.y / 2.0F});

        const auto isPressed {DrawGlyphToggle(id, size, isLinked, DrawLinkGlyph)};
        ImGui::SetCursorScreenPos(cursor);
        return isPressed;
    }

    void BeginTextureSampling(ImDrawList *const drawList)
    {
        drawList->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerFromTex, nullptr);
    }

    void BeginFilteredSampling(ImDrawList *const drawList, const bool isSmooth)
    {
        const auto &platform {ImGui::GetPlatformIO()};
        drawList->AddCallback(isSmooth ? platform.DrawCallback_SetSamplerLinear : platform.DrawCallback_SetSamplerNearest, nullptr);
    }

    void EndTextureSampling(ImDrawList *const drawList)
    {
        drawList->AddCallback(ImGui::GetPlatformIO().DrawCallback_ResetRenderState, nullptr);
    }

    void EndInkCombo()
    {
        ImGui::EndCombo();
    }

    void DrawHeading(const char *const text, ImFont *const font, const float size, const ImU32 color)
    {
        ImGui::PushFont(font, size);
        ImGui::PushStyleColor(ImGuiCol_Text, color);
        ImGui::TextUnformatted(text);
        ImGui::PopStyleColor();
        ImGui::PopFont();
    }

    void EndSection()
    {
        const auto min {ImGui::GetCursorScreenPos()};
        const auto width {ImGui::GetContentRegionAvail().x};

        ImGui::GetWindowDrawList()->AddLine(ImVec2 {min.x, min.y + kSectionRuleOffset}, ImVec2 {min.x + width, min.y + kSectionRuleOffset}, ImGui::GetColorU32(GetColors().blue));
        ImGui::Dummy(ImVec2 {width, 2.0F * kSectionRuleOffset});
    }

    void DrawSpinner(const ImVec2 center, const float radius)
    {
        const auto from {static_cast<float>(ImGui::GetTime()) * kSpinnerTurnsPerSecond * 2.0F * std::numbers::pi_v<float>};
        auto *const drawList {ImGui::GetWindowDrawList()};

        drawList->PathArcTo(center, radius, from, from + kSpinnerArc, kSpinnerSegments);
        drawList->PathStroke(ImGui::GetColorU32(GetColors().blue), ImDrawFlags_None, 2.5F);
    }

    void DrawChecker(ImDrawList *const drawList, const ImVec2 min, const ImVec2 max)
    {
        const auto clipMin {drawList->GetClipRectMin()};
        const auto clipMax {drawList->GetClipRectMax()};
        const auto visibleMin {ImVec2 {std::max(min.x, clipMin.x), std::max(min.y, clipMin.y)}};
        const auto visibleMax {ImVec2 {std::min(max.x, clipMax.x), std::min(max.y, clipMax.y)}};

        if (visibleMin.x >= visibleMax.x || visibleMin.y >= visibleMax.y)
        {
            return;
        }

        drawList->AddRectFilled(visibleMin, visibleMax, GetColors().checkerLight);

        const auto firstColumn {static_cast<int>(std::floor((visibleMin.x - min.x) / kTile))};
        auto row {static_cast<int>(std::floor((visibleMin.y - min.y) / kTile))};

        for (auto y {min.y + static_cast<float>(row) * kTile}; y < visibleMax.y; y += kTile, ++row)
        {
            auto column {firstColumn};

            for (auto x {min.x + static_cast<float>(firstColumn) * kTile}; x < visibleMax.x; x += kTile, ++column)
            {
                if ((row + column) % 2 == 0)
                {
                    continue;
                }

                drawList->AddRectFilled(ImVec2 {std::max(x, visibleMin.x), std::max(y, visibleMin.y)}, ImVec2 {std::min(x + kTile, visibleMax.x), std::min(y + kTile, visibleMax.y)}, GetColors().checkerDark);
            }
        }
    }

    void DrawEmptyState(const char *const title, const char *const detail)
    {
        const auto available {ImGui::GetContentRegionAvail()};
        const auto width {std::min(available.x - kEmptyStateMargin, kEmptyStateMaxWidth)};

        ImGui::SetCursorPos(ImVec2 {ImGui::GetCursorPosX() + (available.x - width) / 2.0F, ImGui::GetCursorPosY() + available.y * kEmptyStateTopRatio});
        ImGui::BeginGroup();
        DrawHeading(title, GetFonts().heavy, kPaneTitleSize, GetColors().blue);
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + width);
        ImGui::PushStyleColor(ImGuiCol_Text, GetColors().mutedInk);
        ImGui::TextUnformatted(detail);
        ImGui::PopStyleColor();
        ImGui::PopTextWrapPos();
        ImGui::EndGroup();
    }

    void DrawNote(const std::string &text)
    {
        ImGui::PushFont(GetFonts().body, kSmallTextSize + 1.0F);
        ImGui::PushStyleColor(ImGuiCol_Text, GetColors().mutedInk);
        ImGui::PushTextWrapPos(0.0F);
        ImGui::TextUnformatted(text.c_str());
        ImGui::PopTextWrapPos();
        ImGui::PopStyleColor();
        ImGui::PopFont();
    }

    void BeginMuted(const bool isMuted)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * (isMuted ? kMutedAlpha : 1.0F));
    }

    void EndMuted()
    {
        ImGui::PopStyleVar();
    }

    void BeginField(const char *const label)
    {
        const auto start {ImGui::GetCursorPosX()};
        const auto top {ImGui::GetCursorPosY()};
        const auto labelW {ComputeFieldLabelWidth()};
        const auto labelH {MeasureFieldLabel(label, labelW).y};

        PushFieldLabelFont();

        const auto rowH {std::max(labelH, ImGui::GetFrameHeight())};

        ImGui::SetCursorPosY(top + (rowH - labelH) / 2.0F);
        ImGui::PushTextWrapPos(start + ComputeFieldTextLimit(labelW));
        ImGui::TextUnformatted(label);
        ImGui::PopTextWrapPos();
        ImGui::PopFont();
        ImGui::SameLine();
        ImGui::SetCursorPos(ImVec2 {start + labelW, top + (rowH - ImGui::GetFrameHeight()) / 2.0F});
        ImGui::SetNextItemWidth(-FLT_MIN);
    }

    void BeginLinkedFields()
    {
        ImGui::BeginGroup();
    }
}
