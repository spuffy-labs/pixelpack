#include "gui/shell/popups.hpp"
#include "core/version.hpp"
#include "gui/platform/links.hpp"
#include "gui/widgets/theme.hpp"
#include "gui/widgets/widgets.hpp"
#include <imgui_stdlib.h>
#include <algorithm>
#include <array>
#include <format>
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kActionSize {ImVec2 {120.0F, 40.0F}};
        constexpr auto kModalBorderSize {2.0F};
        constexpr auto kModalPadding {ImVec2 {22.0F, 18.0F}};
        constexpr auto kModalFramePadding {ImVec2 {12.0F, 8.0F}};
        constexpr auto kPathInputWidth {520.0F};
        constexpr auto kProgressBarWidth {360.0F};
        constexpr std::size_t kFilesPerSheet {2};
        constexpr auto kAboutTitleExtraSize {8.0F};

        [[nodiscard]] bool DrawActionButton(const char *label)
        {
            return ImGui::Button(label, kActionSize);
        }

        [[nodiscard]] const char *GetPopupName(const Popups::Kind kind) noexcept
        {
            switch (kind)
            {
            case Popups::Kind::unsaved: return "Unsaved changes";
            case Popups::Kind::path: return "Enter a path";
            case Popups::Kind::about: return "About PixelPack";
            case Popups::Kind::credits: return "Credits";
            case Popups::Kind::shortcuts: return "Keyboard shortcuts";
            case Popups::Kind::waiting: return "Waiting";
            case Popups::Kind::exporting: return "Exporting";
            case Popups::Kind::removeFolder: return "Remove the smart folder";
            }

            std::unreachable();
        }

        [[nodiscard]] bool BeginModal(const Popups::Kind kind, const ImGuiWindowFlags flags)
        {
            ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2 {0.5F, 0.5F});
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, kModalBorderSize);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, kModalPadding);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, kModalFramePadding);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, GetColors().paper);
            ImGui::PushFont(GetFonts().heavy, kSheetTitleSize);

            const auto isOpen {ImGui::BeginPopupModal(GetPopupName(kind), nullptr, flags)};

            ImGui::PopFont();
            ImGui::PopStyleColor();
            ImGui::PopStyleVar(3);

            if (isOpen)
            {
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, kModalFramePadding);
            }

            return isOpen;
        }

        void EndModal()
        {
            ImGui::PopStyleVar();
            ImGui::EndPopup();
        }

        [[nodiscard]] bool DrawRemoveFolder(const std::string &name)
        {
            auto isRemoved {false};

            if (!BeginModal(Popups::Kind::removeFolder, ImGuiWindowFlags_AlwaysAutoResize))
            {
                return isRemoved;
            }

            ImGui::Text("Remove %s from the project?", name.c_str());
            ImGui::PushStyleColor(ImGuiCol_Text, GetColors().mutedInk);
            ImGui::TextUnformatted("The folder and its images stay on disk.");
            ImGui::PopStyleColor();
            ImGui::Spacing();

            if (DrawPinkButton("Remove", "", kActionSize))
            {
                isRemoved = true;
                ImGui::CloseCurrentPopup();
            }

            ImGui::SameLine();

            if (DrawActionButton("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            {
                ImGui::CloseCurrentPopup();
            }

            EndModal();
            return isRemoved;
        }

        [[nodiscard]] bool DrawPath(std::string &text, std::optional<std::string> &accepted)
        {
            if (!BeginModal(Popups::Kind::path, ImGuiWindowFlags_AlwaysAutoResize))
            {
                return false;
            }

            ImGui::TextUnformatted("No file dialog is available (install zenity or kdialog). Type the path instead:");
            ImGui::SetNextItemWidth(kPathInputWidth);
            ImGui::InputText("##path", &text);

            if (DrawPinkButton("OK", "", kActionSize))
            {
                accepted = text;
                ImGui::CloseCurrentPopup();
            }

            ImGui::SameLine();

            if (DrawActionButton("Cancel"))
            {
                ImGui::CloseCurrentPopup();
            }

            EndModal();
            return true;
        }

        [[nodiscard]] Popups::Choice DrawUnsaved(const std::string &projectName)
        {
            auto choice {Popups::Choice::none};

            if (!BeginModal(Popups::Kind::unsaved, ImGuiWindowFlags_AlwaysAutoResize))
            {
                return choice;
            }

            ImGui::Text("Save the changes to %s?", projectName.c_str());

            ImGui::Spacing();

            if (DrawPinkButton("Save", "", kActionSize))
            {
                choice = Popups::Choice::save;
            }

            ImGui::SameLine();

            if (DrawActionButton("Discard"))
            {
                choice = Popups::Choice::discard;
            }

            ImGui::SameLine();

            if (DrawActionButton("Cancel"))
            {
                choice = Popups::Choice::cancel;
            }

            if (choice != Popups::Choice::none)
            {
                ImGui::CloseCurrentPopup();
            }

            EndModal();
            return choice;
        }

        void DrawWaiting(const bool isWaiting)
        {
            if (!BeginModal(Popups::Kind::waiting, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar))
            {
                return;
            }

            if (!isWaiting)
            {
                ImGui::CloseCurrentPopup();
            }

            ImGui::TextUnformatted("Waiting for the file dialog...");
            EndModal();
        }

        void DrawExporting(const ExportProgress &progress)
        {
            if (!BeginModal(Popups::Kind::exporting, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove))
            {
                return;
            }

            if (!progress.isActive)
            {
                ImGui::CloseCurrentPopup();
            }

            const auto sheets {progress.total / kFilesPerSheet};
            const auto isDeterminate {sheets > 1};
            const auto current {std::min(progress.done / kFilesPerSheet + 1, sheets)};
            const auto overlay {isDeterminate ? std::format("Sheet {} of {}", current, sheets) : std::string {}};
            const auto fraction {isDeterminate ? static_cast<float>(progress.done) / static_cast<float>(progress.total) : -1.0F * static_cast<float>(ImGui::GetTime())};

            ImGui::TextUnformatted("Exporting the sprite sheets...");
            ImGui::ProgressBar(fraction, ImVec2 {kProgressBarWidth, 0.0F}, overlay.c_str());
            ImGui::TextDisabled("%s", progress.step.c_str());
            EndModal();
        }

        void DrawAbout()
        {
            if (!BeginModal(Popups::Kind::about, ImGuiWindowFlags_AlwaysAutoResize))
            {
                return;
            }

            DrawHeading("PixelPack", GetFonts().wordmark, kPaneTitleSize + kAboutTitleExtraSize, GetColors().pink);
            ImGui::Text("Version %s", std::string {GetVersion()}.c_str());
            ImGui::TextUnformatted("Open-source texture atlas packer.");
            ImGui::TextUnformatted("Released under the MIT License.");
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(GetColors().blue), "%s", GetLinkUrl(Link::repository));
            ImGui::Spacing();

            if (DrawActionButton("Copy link"))
            {
                ImGui::SetClipboardText(GetLinkUrl(Link::repository));
            }

            ImGui::SameLine();

            if (DrawActionButton("Close"))
            {
                ImGui::CloseCurrentPopup();
            }

            EndModal();
        }

        void DrawCredits()
        {
            constexpr std::array<std::array<const char *, 3>, 9> kCredits
            {{
                {"Dear ImGui", "Interface", "MIT"},
                {"GLFW", "Window and input", "zlib"},
                {"Portable File Dialogs", "File dialogs", "WTFPL"},
                {"stb", "Images and rectangle packing", "MIT"},
                {"JSON for Modern C++", "Data files", "MIT"},
                {"toml++", "Project files", "MIT"},
                {"CLI11", "Command line", "BSD 3-Clause"},
                {"Barlow", "Interface font", "SIL OFL 1.1"},
                {"Black Han Sans", "Wordmark font", "SIL OFL 1.1"}
            }};

            if (!BeginModal(Popups::Kind::credits, ImGuiWindowFlags_AlwaysAutoResize))
            {
                return;
            }

            ImGui::TextUnformatted("PixelPack is made by Spuffy, with the help of these open-source projects:");
            ImGui::Spacing();

            if (ImGui::BeginTable("credits", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV))
            {
                for (const auto &credit : kCredits)
                {
                    ImGui::TableNextRow();

                    for (const auto *const text : credit)
                    {
                        ImGui::TableNextColumn();
                        ImGui::TextUnformatted(text);
                    }
                }

                ImGui::EndTable();
            }

            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Text, GetColors().mutedInk);
            ImGui::TextUnformatted("The full licenses are in the licenses folder of the download.");
            ImGui::PopStyleColor();
            ImGui::Spacing();

            if (DrawActionButton("Close"))
            {
                ImGui::CloseCurrentPopup();
            }

            EndModal();
        }

        void DrawShortcuts()
        {
            constexpr std::array<std::array<const char *, 2>, 17> kShortcuts
            {{
                {"Ctrl+N", "New project"},
                {"Ctrl+O", "Open a project"},
                {"Ctrl+S", "Save"},
                {"Ctrl+Shift+S", "Save as"},
                {"Ctrl+E", "Export the sprite sheet"},
                {"Ctrl+1 / Ctrl+2 / Ctrl+3", "Atlas view / Sprites view / 9-slice view"},
                {"Double-click a sprite", "Open it in the Sprites view"},
                {"F5", "Refresh the smart folders"},
                {"Alt + mouse wheel", "Zoom the atlas preview"},
                {"Middle button drag", "Move around the atlas preview"},
                {"Click", "Select a sprite or a folder (Sprites and 9-slice views)"},
                {"Shift + drag a 9-slice guide", "Move the opposite guide too"},
                {"Ctrl / Shift + click", "Add to the selection / select a range of the list"},
                {"Ctrl+A", "Select every sprite shown (Sprites view)"},
                {"Ctrl+D", "Disable or enable the selection, or the sprite under the mouse (Atlas view)"},
                {"Esc", "Clear the selection"},
                {"F1", "This list"}
            }};

            if (!BeginModal(Popups::Kind::shortcuts, ImGuiWindowFlags_AlwaysAutoResize))
            {
                return;
            }

            if (ImGui::BeginTable("shortcuts", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV))
            {
                for (const auto &shortcut : kShortcuts)
                {
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(shortcut[0]);
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(shortcut[1]);
                }

                ImGui::EndTable();
            }

            ImGui::Spacing();

            if (DrawActionButton("Close"))
            {
                ImGui::CloseCurrentPopup();
            }

            EndModal();
        }
    }

    Popups::Result Popups::Draw(const std::string &projectName, const bool isWaiting, const ExportProgress &exporting)
    {
        if (requested)
        {
            ImGui::OpenPopup(GetPopupName(*requested));
            requested.reset();
        }

        if (isWaiting && !ImGui::IsPopupOpen(GetPopupName(Kind::waiting)))
        {
            ImGui::OpenPopup(GetPopupName(Kind::waiting));
        }

        if (exporting.isActive && !ImGui::IsPopupOpen(GetPopupName(Kind::exporting)))
        {
            ImGui::OpenPopup(GetPopupName(Kind::exporting));
        }

        Result result {.unsaved = DrawUnsaved(projectName)};
        const auto isPathOpen {DrawPath(pathText, result.path)};

        result.wasPathClosed = wasPathOpen && !isPathOpen;
        result.isFolderRemoved = DrawRemoveFolder(folderName);
        wasPathOpen = isPathOpen;
        DrawWaiting(isWaiting);
        DrawExporting(exporting);
        DrawAbout();
        DrawCredits();
        DrawShortcuts();
        return result;
    }

    void Popups::Open(const Kind kind)
    {
        requested = kind;
    }

    void Popups::AskPath(const std::string &initial)
    {
        pathText = initial;
        requested = Kind::path;
    }

    void Popups::AskRemoveFolder(const std::string &name)
    {
        folderName = name;
        requested = Kind::removeFolder;
    }
}
