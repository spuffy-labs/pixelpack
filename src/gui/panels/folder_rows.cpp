#include "gui/panels/folder_rows.hpp"
#include "gui/panels/sprite_search.hpp"
#include "core/utf8.hpp"
#include "gui/widgets/theme.hpp"
#include "gui/widgets/widgets.hpp"
#include <imgui_internal.h>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kRowPadding {6.0F};
        constexpr auto kCountInset {6.0F};
        constexpr auto kCountNameGap {12.0F};
        constexpr auto kCountBadgeGap {14.0F};
        constexpr auto kFolderGlyphHalfHeight {6.5F};
        constexpr auto kRowBleedLeft {8.0F};
        constexpr auto kRowBleedRight {4.0F};
        constexpr auto kDividerOffset {3.0F};
        constexpr auto kDividerAlpha {0.35F};
        constexpr auto kRowGap {6.0F};

        struct FolderRow
        {
            float headerBottom {0.0F};
            bool isOpen {false};
            bool isRemoved {false};
        };

        [[nodiscard]] float DrawFolderPath(const std::string &path, const ImVec2 position, const float wrapRight, const bool isSelected)
        {
            ImGui::SetCursorScreenPos(position);
            ImGui::PushFont(GetFonts().body, kSmallTextSize + 1.0F);
            ImGui::PushTextWrapPos(wrapRight - 4.0F);
            ImGui::PushStyleColor(ImGuiCol_Text, isSelected ? GetColors().onPink : GetColors().mutedInk);
            ImGui::TextUnformatted(path.c_str());
            ImGui::PopStyleColor();
            ImGui::PopTextWrapPos();
            ImGui::PopFont();

            const auto headerBottom {ImGui::GetCursorScreenPos().y + 2.0F};

            ImGui::Dummy(ImVec2 {0.0F, 2.0F});
            return headerBottom;
        }

        [[nodiscard]] bool DrawFolderNode(const std::filesystem::path &path, const bool isSelected, TreeContext &context)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, isSelected ? GetColors().onPink : GetColors().blue);
            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, IM_COL32(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_HeaderActive, IM_COL32(0, 0, 0, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2 {4.0F, kRowPadding});

            const auto isOpen {ImGui::TreeNodeEx("##folder", ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_AllowOverlap | ImGuiTreeNodeFlags_FramePadding | ImGuiTreeNodeFlags_DrawLinesNone | (context.isSelectable ? ImGuiTreeNodeFlags_OpenOnArrow : ImGuiTreeNodeFlags_None))};

            ImGui::PopStyleVar();
            ImGui::PopStyleColor(3);

            if (context.isSelectable && ImGui::IsItemClicked(ImGuiMouseButton_Left) && !ImGui::IsItemToggledOpen())
            {
                SelectRow(path, !isOpen, context);
            }

            context.rows.push_back(path);
            return isOpen;
        }

        [[nodiscard]] bool DrawFolderTitle(const FolderView &folder, const std::size_t spriteCount, const bool isOpen, const bool isSelected, const ImRect &item, const float rowLeft, const float rowRight, const TreeContext &context)
        {
            auto *const drawList {ImGui::GetWindowDrawList()};
            const auto name {ConvertToUtf8(folder.path.filename().empty() ? folder.path : folder.path.filename())};
            const auto count {folder.isScanning ? std::string {"\u2026"} : std::to_string(spriteCount)};
            const auto ink {isSelected ? GetColors().onPink : IsSpriteDisabled(context.settings.disabledSprites, folder.path) ? GetColors().mutedInk : GetColors().ink};
            const auto isRowHovered {ImGui::IsMouseHoveringRect(ImVec2 {rowLeft, item.Min.y}, ImVec2 {rowRight, item.Max.y})};
            const auto x {item.Min.x + ImGui::GetTreeNodeToLabelSpacing()};
            const auto midY {(item.Min.y + item.Max.y) / 2.0F};
            const auto countW {ImGui::CalcTextSize(count.c_str()).x};
            const auto nameEnd {item.Max.x - std::max(countW, ImGui::GetFrameHeight()) - kCountNameGap};
            auto isRemoved {false};

            DrawFolderGlyph(drawList, ImVec2 {x, midY - kFolderGlyphHalfHeight}, ImGui::GetColorU32(isSelected ? GetColors().onPink : GetColors().blue));
            ImGui::PushStyleColor(ImGuiCol_Text, ink);
            ImGui::RenderTextEllipsis(drawList, ImVec2 {x + kTreeLabelIndent, midY - ImGui::GetFontSize() / 2.0F}, ImVec2 {nameEnd, item.Max.y}, nameEnd, name.c_str(), nullptr, nullptr);
            ImGui::PopStyleColor();

            if (isRowHovered)
            {
                ImGui::SetCursorScreenPos(ImVec2 {item.Max.x - ImGui::GetFrameHeight(), midY - ImGui::GetFrameHeight() / 2.0F});
                isRemoved = DrawCrossButton("##remove", ImGui::GetFrameHeight());
                ImGui::SetItemTooltip("Remove this smart folder from the project (the files are not deleted)");
            }
            else
            {
                drawList->AddText(ImVec2 {item.Max.x - countW - kCountInset, midY - ImGui::GetFontSize() / 2.0F}, ImGui::GetColorU32(ink), count.c_str());
            }

            DrawRuleBadges(context, folder.path, true, isOpen, isSelected, item.Min, item.Max, std::max(countW, ImGui::GetFrameHeight()) + kCountBadgeGap, x + kTreeLabelIndent + ImGui::CalcTextSize(name.c_str()).x + kBadgeGap);
            return isRemoved;
        }

        [[nodiscard]] std::filesystem::path MakeDisplayPath(const std::filesystem::path &path, const std::filesystem::path &projectDir)
        {
            if (projectDir.empty())
            {
                return path;
            }

            const auto relative {path.lexically_relative(projectDir)};
            const auto isInside {!relative.empty() && *relative.begin() != ".."};
            return isInside ? relative : path;
        }

        void DrawFolderContents(const FolderView &folder, TreeContext &context)
        {
            if (folder.isScanning)
            {
                DrawHeading("Scanning\u2026", GetFonts().strong, kTextSize, GetColors().mutedInk);
                return;
            }

            if (!folder.error.empty())
            {
                DrawHeading(folder.error.c_str(), GetFonts().strong, kTextSize, GetColors().pinkInk);
                return;
            }

            !context.filter.IsActive()
                ? DrawSpriteTree(folder.tree, folder.path, context)
                : DrawMatches(folder.tree, folder.path, {}, context);
        }

        [[nodiscard]] FolderRow DrawFolderRow(const FolderView &folder, const std::filesystem::path &projectDir, const std::size_t idx, const std::size_t spriteCount, TreeContext &context)
        {
            const auto rowTop {ImGui::GetCursorScreenPos()};
            const auto width {ImGui::GetContentRegionAvail().x};
            const auto isSelected {context.isSelectable && context.selection.Contains(folder.path)};
            FolderRow row {};

            if (IsRevealInside(context, folder.path) || context.filter.IsActive())
            {
                ImGui::SetNextItemOpen(true);
            }

            ImGui::PushID(static_cast<int>(idx));
            ImGui::PushFont(GetFonts().heavy, kSheetTitleSize + 2.0F);
            row.isOpen = DrawFolderNode(folder.path, isSelected, context);

            const ImRect item {ImGui::GetItemRectMin(), ImGui::GetItemRectMax()};
            const auto labelX {item.Min.x + ImGui::GetTreeNodeToLabelSpacing() + kTreeLabelIndent};
            row.isRemoved = DrawFolderTitle(folder, spriteCount, row.isOpen, isSelected, item, rowTop.x, rowTop.x + width, context);
            ImGui::PopFont();
            row.headerBottom = DrawFolderPath(ConvertToUtf8(MakeDisplayPath(folder.path, projectDir)), ImVec2 {labelX, item.Max.y - 2.0F}, rowTop.x + width, isSelected);

            const auto isHeaderHovered {ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(rowTop, ImVec2 {rowTop.x + width, row.headerBottom})};
            context.isRowHovered |= isHeaderHovered;

            if (context.isSelectable && isHeaderHovered && !ImGui::IsAnyItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                SelectRow(folder.path, false, context);
            }

            if (row.isOpen)
            {
                DrawFolderContents(folder, context);
                ImGui::TreePop();
            }

            ImGui::PopID();
            return row;
        }
    }

    std::optional<std::size_t> DrawFolderRows(const std::vector<FolderView> &folders, const std::filesystem::path &projectDir, TreeContext &context)
    {
        std::optional<std::size_t> removed {};

        for (std::size_t idx {0}; idx < folders.size(); ++idx)
        {
            const auto &folder {folders[idx]};
            const auto spriteCount {context.filter.IsActive() ? CountMatches(context.filter, folder.tree, folder.path, {}) : folder.fileCount};

            if (context.filter.IsActive() && !spriteCount)
            {
                continue;
            }

            auto *const drawList {ImGui::GetWindowDrawList()};
            const auto top {ImGui::GetCursorScreenPos()};
            const auto width {ImGui::GetContentRegionAvail().x};
            drawList->ChannelsSplit(2);
            drawList->ChannelsSetCurrent(1);

            const auto row {DrawFolderRow(folder, projectDir, idx, spriteCount, context)};
            const auto bottom {ImGui::GetCursorScreenPos().y};
            drawList->ChannelsSetCurrent(0);

            if (context.isSelectable && context.selection.Contains(folder.path))
            {
                drawList->AddRectFilled(ImVec2 {top.x - kRowBleedLeft, top.y}, ImVec2 {top.x + width + kRowBleedRight, row.headerBottom}, ImGui::GetColorU32(GetColors().pink));
            }

            drawList->ChannelsMerge();
            drawList->AddLine(ImVec2 {top.x - kRowBleedLeft, bottom + kDividerOffset}, ImVec2 {top.x + width + kRowBleedRight, bottom + kDividerOffset}, ImGui::GetColorU32(GetColors().blue, kDividerAlpha));
            ImGui::Dummy(ImVec2 {0.0F, kRowGap});
            removed = row.isRemoved ? std::optional {idx} : removed;
        }

        return removed;
    }
}
