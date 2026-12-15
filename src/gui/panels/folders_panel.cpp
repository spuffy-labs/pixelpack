#include "gui/panels/folders_panel.hpp"
#include "gui/panels/folder_rows.hpp"
#include "gui/panels/sprite_search.hpp"
#include "gui/shell/panes.hpp"
#include "gui/widgets/theme.hpp"
#include "gui/widgets/widgets.hpp"
#include <imgui_stdlib.h>
#include <cfloat>
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kAddSize {ImVec2 {112.0F, 38.0F}};
        constexpr auto kPanePadding {ImVec2 {18.0F, 16.0F}};
        constexpr auto kTitleButtonGap {12.0F};
        constexpr auto kRevealFrames {2};

        [[nodiscard]] std::string FormatMatchCount(const std::size_t count)
        {
            return count == 0
                ? "No sprites match."
                : count == 1 ? "1 sprite matches." : std::format("{} sprites match.", count);
        }

        void DrawHeader(Command &command)
        {
            const auto available {ImGui::GetContentRegionAvail().x};

            ImGui::PushFont(GetFonts().heavy, kPaneTitleSize);

            const auto titleW {ImGui::CalcTextSize("Smart folders").x};

            ImGui::PopFont();

            const auto isInline {titleW + kTitleButtonGap + kAddSize.x <= available};
            const auto top {ImGui::GetCursorPosY()};

            ImGui::SetCursorPosY(top + (isInline ? (kAddSize.y - kPaneTitleSize) / 2.0F : 0.0F));
            DrawHeading("Smart folders", GetFonts().heavy, kPaneTitleSize, GetColors().blue);

            if (isInline)
            {
                ImGui::SameLine(ImGui::GetContentRegionMax().x - kAddSize.x);
                ImGui::SetCursorPosY(top);
            }

            if (DrawAddFolderButton(isInline ? kAddSize : ImVec2 {available, kAddSize.y}))
            {
                command = Command::addFolder;
            }

            ImGui::Dummy(ImVec2 {0.0F, 4.0F});
        }

        void DrawEmptyHint()
        {
            ImGui::PushTextWrapPos(0.0F);
            ImGui::PushStyleColor(ImGuiCol_Text, GetColors().mutedInk);
            ImGui::TextUnformatted("Add a folder of images, or drop folders on the window. Subfolders are included, and the atlas repacks when the files change.");
            ImGui::PopStyleColor();
            ImGui::PopTextWrapPos();
        }
    }

    Command FoldersPanel::Draw(const ImRect &rect, Document &doc, Selection &selection, const View view)
    {
        auto command {Command::none};
        previousRows = std::exchange(rows, {});

        if (BeginPane("##folders", rect, kPanePadding))
        {
            DrawHeader(command);

            const auto &folders {doc.GetFolders()};

            if (auto taken {selection.TakeReveal(Reveal::tree)})
            {
                reveal = std::move(taken);
                revealFrames = kRevealFrames;
            }

            const auto loweredFilter {ConvertToLowercase(filter)};
            
            TreeContext context
            {
                .isSelectable = view != View::atlas,
                .scales = doc.GetSettings().spriteScales,
                .disabled = doc.GetSettings().disabledSprites,
                .selection = selection,
                .reveal = reveal,
                .filter = loweredFilter,
                .order = previousRows,
                .rows = rows,
                .command = command
            };

            if (folders.empty())
            {
                DrawEmptyHint();
            }
            else
            {
                ImGui::SetNextItemWidth(-FLT_MIN);
                ImGui::InputTextWithHint("##find", "Find sprites by name", &filter);
                DrawMatchesBar(folders, loweredFilter, selection, context.isSelectable);
                ImGui::Dummy(ImVec2 {0.0F, 4.0F});
            }

            const auto removed {DrawFolderRows(folders, doc.GetDir(), context)};

            if (context.isSelectable && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered() && !context.isRowHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                selection.Clear();
            }

            if (removed)
            {
                removal = folders[*removed].path;
                command = Command::removeFolder;
            }

            if (revealFrames > 0 && --revealFrames == 0)
            {
                reveal.reset();
            }
        }

        EndPane();
        return command;
    }

    std::optional<std::filesystem::path> FoldersPanel::TakeRemoval()
    {
        return std::exchange(removal, std::nullopt);
    }

    void FoldersPanel::DrawMatchesBar(const std::vector<FolderView> &folders, const std::string &loweredFilter, Selection &selection, const bool isSelectable)
    {
        const auto isSelectAll {isSelectable && !ImGui::IsAnyItemActive() && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_A)};

        if (loweredFilter.empty())
        {
            return;
        }

        std::vector<std::filesystem::path> matches {};

        for (const auto &folder : folders)
        {
            CollectMatches(folder.tree, folder.path, {}, loweredFilter, matches);
        }

        ImGui::Dummy(ImVec2 {0.0F, 2.0F});

        if (!isSelectable || matches.empty())
        {
            ImGui::PushFont(GetFonts().body, kSmallTextSize + 1.0F);
            ImGui::PushStyleColor(ImGuiCol_Text, GetColors().mutedInk);
            ImGui::TextUnformatted(FormatMatchCount(matches.size()).c_str());
            ImGui::PopStyleColor();
            ImGui::PopFont();
            return;
        }

        ImGui::PushFont(GetFonts().strong, kTextSize);

        if (ImGui::Button(matches.size() == 1 ? "Select the match" : std::format("Select all {}", matches.size()).c_str(), ImVec2 {-FLT_MIN, 0.0F}) || isSelectAll)
        {
            selection.SelectAll(matches);
        }

        ImGui::PopFont();
        ImGui::SetItemTooltip("Select every sprite that matches the search (Ctrl+A)");
    }
}
