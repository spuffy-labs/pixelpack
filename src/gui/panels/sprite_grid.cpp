#include "gui/panels/sprite_panel.hpp"
#include "gui/panels/sprite_preview.hpp"
#include "core/utf8.hpp"
#include "gui/widgets/theme.hpp"
#include "gui/widgets/widgets.hpp"
#include <cmath>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kCellW {148.0F};
        constexpr auto kThumbH {112.0F};
        constexpr auto kLabelH {26.0F};
        constexpr auto kCellH {kThumbH + kLabelH};
        constexpr auto kCellGap {10.0F};
        constexpr auto kThumbPadding {16.0F};
        constexpr auto kMaxThumbZoom {4.0F};
        constexpr auto kLabelInsetX {6.0F};
        constexpr auto kLabelInsetY {4.0F};
        constexpr auto kBadgeMargin {4.0F};
        constexpr auto kBadgePadding {ImVec2 {4.0F, 2.0F}};
        constexpr auto kHintGap {6.0F};
        constexpr auto kDisabledVeil {0.7F};

        void ScrollToReveal(const std::span<const std::filesystem::path> order, const std::optional<std::filesystem::path> &reveal, const int columns)
        {
            const auto revealed {reveal ? std::ranges::find(order, *reveal) : order.end()};

            if (revealed == order.end())
            {
                return;
            }

            const auto top {static_cast<float>((revealed - order.begin()) / columns) * (kCellH + kCellGap)};
            const auto height {ImGui::GetWindowHeight()};

            if (top < ImGui::GetScrollY() || top + kCellH > ImGui::GetScrollY() + height)
            {
                ImGui::SetScrollY(std::max(0.0F, top - (height - kCellH) / 2.0F));
            }
        }

        void DrawCellThumbnail(ImDrawList *const drawList, const SpriteImage &image, const ImVec2 cellMin, const float cellW)
        {
            const auto size {image.isLoaded ? ImVec2 {static_cast<float>(image.w), static_cast<float>(image.h)} : ImVec2 {cellW - kThumbPadding, kThumbH - kThumbPadding}};
            const auto fit {std::min({(cellW - kThumbPadding) / std::max(size.x, 1.0F), (kThumbH - kThumbPadding) / std::max(size.y, 1.0F), kMaxThumbZoom})};
            const auto thumbMin {ImVec2 {std::floor(cellMin.x + (cellW - size.x * fit) / 2.0F), std::floor(cellMin.y + (kThumbH - size.y * fit) / 2.0F)}};
            const auto thumbMax {ImVec2 {thumbMin.x + size.x * fit, thumbMin.y + size.y * fit}};

            if (image.isLoaded)
            {
                DrawChecker(drawList, thumbMin, thumbMax);
                DrawSpriteImage(drawList, image, thumbMin, thumbMax);
                return;
            }

            ImGui::PushFont(GetFonts().body, kSmallTextSize + 1.0F);
            DrawSpritePlaceholder(drawList, image, thumbMin, thumbMax);
            ImGui::PopFont();
        }

        void DrawCellBadge(ImDrawList *const drawList, const double scale, const ImVec2 cellMin, const ImVec2 cellMax)
        {
            const auto badge {std::format("\u00d7{:g}", scale)};
            const auto badgeW {ImGui::CalcTextSize(badge.c_str()).x};

            drawList->AddRectFilled(ImVec2 {cellMax.x - badgeW - (kBadgeMargin + 2.0F * kBadgePadding.x), cellMin.y + kBadgeMargin}, ImVec2 {cellMax.x - kBadgeMargin, cellMin.y + (kBadgeMargin + 2.0F * kBadgePadding.y) + ImGui::GetFontSize()}, ImGui::GetColorU32(GetColors().pinkInk), 3.0F);
            drawList->AddText(ImVec2 {cellMax.x - badgeW - (kBadgeMargin + kBadgePadding.x), cellMin.y + (kBadgeMargin + kBadgePadding.y)}, ImGui::GetColorU32(GetColors().onPink), badge.c_str());
        }

        void DrawCell(const std::span<const std::filesystem::path> order, const std::size_t item, const ImVec2 cellMin, const float cellW, Selection &selection, SpriteImages &images, const ProjectSettings &settings)
        {
            auto *const drawList {ImGui::GetWindowDrawList()};
            const auto &path {order[item]};
            const auto image {images.Request(path)};
            const auto cellMax {ImVec2 {cellMin.x + cellW, cellMin.y + kCellH}};

            ImGui::SetCursorScreenPos(cellMin);
            ImGui::PushID(static_cast<int>(item));

            if (ImGui::InvisibleButton("##cell", ImVec2 {cellW, kCellH}))
            {
                selection.Click(path, order, Reveal::tree);
            }

            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            {
                selection.SelectOnly(path, Reveal::tree);
            }

            const auto isHovered {ImGui::IsItemHovered()};
            const auto isSelected {selection.Contains(path)};
            const auto name {ConvertToUtf8(path.filename())};
            const auto &scales {settings.spriteScales};
            const auto rule {FindSpriteRule(scales, path)};
            const auto isDisabled {IsSpriteDisabled(settings.disabledSprites, path)};

            drawList->AddRectFilled(cellMin, cellMax, ImGui::GetColorU32(isHovered ? GetColors().overprintTint : GetColors().blueTint));
            DrawCellThumbnail(drawList, image, cellMin, cellW);

            if (isDisabled)
            {
                drawList->AddRectFilled(cellMin, cellMax, ImGui::GetColorU32(GetColors().paper, kDisabledVeil));
            }

            drawList->AddRect(cellMin, cellMax, ImGui::GetColorU32(isSelected ? GetColors().pink : GetColors().blue), 0.0F, ImDrawFlags_None, isSelected ? 2.0F : 1.0F);
            ImGui::PushFont(GetFonts().body, kSmallTextSize + 1.0F);
            ImGui::PushStyleColor(ImGuiCol_Text, isDisabled ? GetColors().mutedInk : GetColors().ink);
            ImGui::RenderTextEllipsis(drawList, ImVec2 {cellMin.x + kLabelInsetX, cellMax.y - kLabelH + kLabelInsetY}, ImVec2 {cellMax.x - kLabelInsetX, cellMax.y}, cellMax.x - kLabelInsetX, name.c_str(), nullptr, nullptr);
            ImGui::PopStyleColor();

            if (rule != scales.end() && rule->second != 1.0)
            {
                DrawCellBadge(drawList, rule->second, cellMin, cellMax);
            }

            ImGui::PopFont();
            ImGui::SetItemTooltip(isDisabled ? "%s (disabled)" : "%s", name.c_str());
            ImGui::PopID();
        }
    }

    void SpritePanel::DrawGrid(const Document &doc, const std::span<const std::filesystem::path> order, Selection &selection, SpriteImages &images)
    {
        DrawHeading(std::format("{} sprites", order.size()).c_str(), GetFonts().heavy, kSectionSize, GetColors().blue);
        ImGui::PushFont(GetFonts().body, kSmallTextSize + 1.0F);
        ImGui::PushStyleColor(ImGuiCol_Text, GetColors().mutedInk);
        ImGui::TextUnformatted("Click to select, Ctrl + click to add, Shift + click for a range. Double-click to open a sprite.");
        ImGui::PopStyleColor();
        ImGui::PopFont();
        ImGui::Dummy(ImVec2 {0.0F, kHintGap});
        ImGui::BeginChild("Grid");

        const auto available {ImGui::GetContentRegionAvail().x};
        const auto columns {std::max(1, static_cast<int>((available + kCellGap) / (kCellW + kCellGap)))};
        const auto cellW {std::floor((available - kCellGap * static_cast<float>(columns - 1)) / static_cast<float>(columns))};
        const auto rows {(static_cast<int>(order.size()) + columns - 1) / columns};
        ImGuiListClipper clipper {};

        ScrollToReveal(order, selection.TakeReveal(Reveal::grid), columns);
        clipper.Begin(rows, kCellH + kCellGap);

        while (clipper.Step())
        {
            for (auto row {clipper.DisplayStart}; row < clipper.DisplayEnd; ++row)
            {
                const auto rowStart {ImGui::GetCursorScreenPos()};

                for (auto column {0}; column < columns; ++column)
                {
                    const auto item {static_cast<std::size_t>(row * columns + column)};

                    if (item >= order.size())
                    {
                        break;
                    }

                    DrawCell(order, item, ImVec2 {rowStart.x + static_cast<float>(column) * (cellW + kCellGap), rowStart.y}, cellW, selection, images, doc.GetSettings());
                }

                ImGui::SetCursorScreenPos(ImVec2 {rowStart.x, rowStart.y + kCellH + kCellGap});
                ImGui::Dummy(ImVec2 {0.0F, 0.0F});
            }
        }

        clipper.End();

        if (!ImGui::IsAnyItemActive() && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_A))
        {
            selection.SelectAll(order);
        }

        if (ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            selection.Clear();
        }

        ImGui::EndChild();
    }
}
