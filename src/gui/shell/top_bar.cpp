#include "gui/shell/top_bar.hpp"
#include "gui/shell/menus.hpp"
#include "gui/shell/panes.hpp"
#include "gui/widgets/theme.hpp"
#include "gui/widgets/widgets.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kBarPadding {ImVec2 {18.0F, 0.0F}};
        constexpr auto kSectionGap {30.0F};
        constexpr auto kCornerRounding {3.0F};
        constexpr auto kExportSize {ImVec2 {206.0F, 54.0F}};
        constexpr auto kThemeSize {ImVec2 {44.0F, 44.0F}};
        constexpr auto kThemeGap {16.0F};
        constexpr auto kWordmarkShadowOffset {ImVec2 {2.0F, 1.5F}};
        constexpr auto kWordmarkShadowAlpha {0.55F};
        constexpr auto kWordmarkAlpha {0.94F};
        constexpr auto kAppMenuOffset {6.0F};
        constexpr auto kDirtyMarkerWidth {16.0F};
        constexpr auto kDirtyMarkerOffset {9.0F};
        constexpr auto kDirtyMarkerHeightRatio {0.42F};
        constexpr auto kDirtyMarkerRadius {3.5F};
        constexpr auto kSegmentPadding {16.0F};
        constexpr auto kActionPadding {12.0F};
        constexpr auto kActionGap {14.0F};
        constexpr auto kActionClearance {24.0F};
        constexpr auto kActionExtraHeight {4.0F};

        [[nodiscard]] float ComputeExportX()
        {
            return ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x - kExportSize.x;
        }

        [[nodiscard]] float ComputeThemeX()
        {
            return ComputeExportX() - kThemeGap - kThemeSize.x;
        }

        [[nodiscard]] ImU32 PickInkColor(const bool isOn, const ImU32 onColor, const bool isHovered) noexcept
        {
            return isOn
                ? onColor
                : isHovered ? GetColors().overprint : GetColors().blue;
        }

        [[nodiscard]] Command MakeShowCommand(const View value) noexcept
        {
            switch (value)
            {
            case View::sprites: return Command::showSprites;
            case View::slices: return Command::showSlices;
            case View::atlas: return Command::showAtlas;
            }

            std::unreachable();
        }

        void CenterVertically(const float barHeight, const float itemHeight)
        {
            ImGui::SetCursorPosY((barHeight - itemHeight) / 2.0F);
        }

        void DrawWordmark(const float barHeight, const Document &doc, Command &command)
        {
            constexpr auto kText {"PixelPack"};
            ImGui::PushFont(GetFonts().wordmark, kWordmarkSize);
            const auto size {ImGui::CalcTextSize(kText)};

            CenterVertically(barHeight, size.y);

            if (ImGui::InvisibleButton("##wordmark", size))
            {
                OpenAppMenu();
            }

            const auto min {ImGui::GetItemRectMin()};
            auto *const drawList {ImGui::GetWindowDrawList()};
            drawList->AddText(ImVec2 {min.x + kWordmarkShadowOffset.x, min.y + kWordmarkShadowOffset.y}, ImGui::GetColorU32(GetColors().blue, kWordmarkShadowAlpha), kText);
            drawList->AddText(min, ImGui::GetColorU32(ImGui::IsItemHovered() ? GetColors().overprint : GetColors().pink, kWordmarkAlpha), kText);
            ImGui::PopFont();
            ImGui::SetItemTooltip("Menu: projects, folders, shortcuts and help");
            ImGui::SetNextWindowPos(ImVec2 {min.x, min.y + size.y + kAppMenuOffset});
            DrawAppMenu(doc, command);
        }

        void DrawProjectName(const float barHeight, const Document &doc)
        {
            const auto name {doc.GetName()};
            ImGui::PushFont(GetFonts().strong, kActionTextSize);
            const auto size {ImGui::CalcTextSize(name.c_str())};
            CenterVertically(barHeight, size.y);
            ImGui::TextUnformatted(name.c_str());
            ImGui::PopFont();

            if (!doc.IsDirty())
            {
                return;
            }

            const auto max {ImGui::GetItemRectMax()};

            ImGui::SetItemTooltip("Unsaved changes");
            ImGui::SameLine(0.0F, 0.0F);
            ImGui::Dummy(ImVec2 {kDirtyMarkerWidth, size.y});
            ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2 {max.x + kDirtyMarkerOffset, max.y - size.y * kDirtyMarkerHeightRatio}, kDirtyMarkerRadius, ImGui::GetColorU32(GetColors().pink));
        }

        void DrawMoonGlyph(ImDrawList *const drawList, const ImVec2 center, const ImU32 color)
        {
            constexpr auto kRadius {10.0F};
            constexpr auto kTilt {-0.75F};
            constexpr auto kSpread {1.25F};
            constexpr auto kBluntTip {0.14F};
            constexpr std::size_t kOuterSegments {24};
            constexpr std::size_t kInnerSegments {16};
            constexpr auto kPi {std::numbers::pi_v<float>};
            const auto offset {2.0F * kRadius * std::cos(kSpread)};
            const auto cutCenter {ImVec2 {offset * std::cos(kTilt), offset * std::sin(kTilt)}};
            const auto PointOn {[](const ImVec2 origin, const float angle)
            {
                return ImVec2 {origin.x + kRadius * std::cos(angle), origin.y + kRadius * std::sin(angle)};
            }};

            const auto outerFrom {kTilt + kSpread};
            const auto outerTo {kTilt + 2.0F * kPi - kSpread};
            const auto innerFrom {kTilt + kPi + kSpread - kBluntTip};
            const auto innerTo {kTilt + kPi - kSpread + kBluntTip};
            std::array<ImVec2, kOuterSegments + kInnerSegments + 2> points {};

            for (std::size_t idx {0}; idx <= kOuterSegments; ++idx)
            {
                points[idx] = PointOn(ImVec2 {0.0F, 0.0F}, outerFrom + (outerTo - outerFrom) * static_cast<float>(idx) / kOuterSegments);
            }

            for (std::size_t idx {0}; idx <= kInnerSegments; ++idx)
            {
                points[kOuterSegments + 1 + idx] = PointOn(cutCenter, innerFrom + (innerTo - innerFrom) * static_cast<float>(idx) / kInnerSegments);
            }

            auto bounds {std::pair {points.front(), points.front()}};

            for (const auto &point : points)
            {
                bounds.first = ImVec2 {std::min(bounds.first.x, point.x), std::min(bounds.first.y, point.y)};
                bounds.second = ImVec2 {std::max(bounds.second.x, point.x), std::max(bounds.second.y, point.y)};
            }

            const auto shift {ImVec2 {center.x - (bounds.first.x + bounds.second.x) / 2.0F, center.y - (bounds.first.y + bounds.second.y) / 2.0F}};

            for (auto &point : points)
            {
                point = ImVec2 {point.x + shift.x, point.y + shift.y};
            }

            drawList->AddConcavePolyFilled(points.data(), static_cast<int>(points.size()), color);
        }

        void DrawThemeToggle(const float barHeight, Command &command)
        {
            const auto isDark {GetCurrentTheme() == Theme::dark};
            ImGui::SameLine(std::max(ImGui::GetCursorPosX(), ComputeThemeX()));
            CenterVertically(barHeight, kThemeSize.y);

            if (ImGui::InvisibleButton("##theme", kThemeSize))
            {
                command = Command::toggleTheme;
            }

            const auto isHovered {ImGui::IsItemHovered()};
            const auto min {ImGui::GetItemRectMin()};
            const auto max {ImGui::GetItemRectMax()};
            const auto center {ImVec2 {(min.x + max.x) / 2.0F, (min.y + max.y) / 2.0F}};
            auto *const drawList {ImGui::GetWindowDrawList()};

            if (isDark || isHovered)
            {
                drawList->AddRectFilled(min, max, ImGui::GetColorU32(isDark ? GetColors().pinkTint : GetColors().overprintTint), kCornerRounding);
            }

            drawList->AddRect(min, max, ImGui::GetColorU32(isDark ? GetColors().pink : GetColors().blue), kCornerRounding);
            DrawMoonGlyph(drawList, center, ImGui::GetColorU32(PickInkColor(isDark, GetColors().pinkInk, isHovered)));
            ImGui::SetItemTooltip(isDark ? "Dark mode is on: switch back to light paper" : "Dark mode: print on dark paper");
        }

        void DrawViewSegment(const char *label, const View value, const View current, Command &command, const float height)
        {
            const auto isOn {value == current};
            ImGui::PushFont(GetFonts().heavy, kButtonTextSize);
            const auto textSize {ImGui::CalcTextSize(label, nullptr, true)};
            const auto isPressed {ImGui::InvisibleButton(label, ImVec2 {textSize.x + 2.0F * kSegmentPadding, height})};
            const auto isHovered {ImGui::IsItemHovered()};
            const auto min {ImGui::GetItemRectMin()};
            const auto max {ImGui::GetItemRectMax()};
            auto *const drawList {ImGui::GetWindowDrawList()};

            if (isOn)
            {
                drawList->AddRectFilled(min, max, ImGui::GetColorU32(GetColors().pink), kCornerRounding);
            }
            else if (isHovered)
            {
                drawList->AddRectFilled(min, max, ImGui::GetColorU32(GetColors().overprintTint), kCornerRounding);
            }

            drawList->AddText(ImVec2 {min.x + kSegmentPadding, min.y + (height - textSize.y) / 2.0F}, ImGui::GetColorU32(PickInkColor(isOn, GetColors().onPink, isHovered)), label, ImGui::FindRenderedTextEnd(label));
            ImGui::PopFont();

            if (isPressed && !isOn)
            {
                command = MakeShowCommand(value);
            }
        }

        void DrawViewSwitch(const float barHeight, const View view, Command &command)
        {
            constexpr auto kHeight {44.0F};
            CenterVertically(barHeight, kHeight);
            const auto min {ImGui::GetCursorScreenPos()};
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2 {0.0F, 0.0F});
            DrawViewSegment("Atlas", View::atlas, view, command, kHeight);
            ImGui::SetItemTooltip("Pack the sprites and preview the atlas (Ctrl+1)");
            ImGui::SetCursorScreenPos(ImVec2 {ImGui::GetItemRectMax().x, min.y});
            DrawViewSegment("Sprites", View::sprites, view, command, kHeight);
            ImGui::SetItemTooltip("Browse the sprites and change their settings (Ctrl+2)");
            ImGui::SetCursorScreenPos(ImVec2 {ImGui::GetItemRectMax().x, min.y});
            DrawViewSegment("9-Slice", View::slices, view, command, kHeight);
            ImGui::SetItemTooltip("Mark the borders that stay sharp when a UI sprite is resized (Ctrl+3)");
            ImGui::PopStyleVar();
            ImGui::GetWindowDrawList()->AddRect(min, ImVec2 {ImGui::GetItemRectMax().x, min.y + kHeight}, ImGui::GetColorU32(GetColors().blue), kCornerRounding);
            ImGui::SameLine(0.0F, kSectionGap);
        }

        void DrawAction(const char *label, const char *tooltip, const Command value, Command &command, const float barHeight)
        {
            ImGui::PushFont(GetFonts().strong, kActionTextSize);
            const auto width {ImGui::CalcTextSize(label, nullptr, true).x + kActionPadding};
            ImGui::PopFont();

            if (ImGui::GetCursorPosX() + width > ComputeThemeX() - kActionClearance)
            {
                return;
            }

            CenterVertically(barHeight, ImGui::GetFrameHeight() + kActionExtraHeight);

            if (DrawTextButton(label))
            {
                command = value;
            }

            ImGui::SetItemTooltip("%s", tooltip);
            ImGui::SameLine(0.0F, kActionGap);
        }

        void DrawFileActions(const float barHeight, const Document &doc, Command &command)
        {
            DrawAction("New", "New project (Ctrl+N)", Command::newProject, command, barHeight);
            DrawAction("Open", "Open a project (Ctrl+O)", Command::openProject, command, barHeight);
            ImGui::BeginDisabled(doc.GetPath() && !doc.IsDirty());
            DrawAction("Save", "Save the project (Ctrl+S)", Command::save, command, barHeight);
            ImGui::EndDisabled();
            DrawAction("Save as", "Save the project with another name (Ctrl+Shift+S)", Command::saveAs, command, barHeight);
        }

        void DrawExport(const float barHeight, const Document &doc, Command &command)
        {
            ImGui::SameLine(0.0F, kThemeGap);
            CenterVertically(barHeight, kExportSize.y);
            ImGui::BeginDisabled(!doc.GetBuilt());

            if (DrawPinkButton("Export##export", "Ctrl+E", kExportSize))
            {
                command = Command::exportAtlas;
            }

            ImGui::EndDisabled();
            ImGui::SetItemTooltip("Write the atlas and its JSON next to the project file (Ctrl+E)");
        }
    }

    Command DrawTopBar(const ImRect &rect, const Document &doc, const View view)
    {
        auto command {Command::none};
        const auto height {rect.GetHeight()};

        if (BeginPane("##topBar", rect, kBarPadding, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
        {
            DrawWordmark(height, doc, command);
            ImGui::SameLine(0.0F, kSectionGap);
            DrawProjectName(height, doc);
            ImGui::SameLine(0.0F, kSectionGap);
            DrawViewSwitch(height, view, command);
            DrawFileActions(height, doc, command);
            DrawThemeToggle(height, command);
            DrawExport(height, doc, command);
        }

        EndPane();
        return command;
    }
}
