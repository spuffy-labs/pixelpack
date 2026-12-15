#include "gui/shell/menus.hpp"
#include "gui/widgets/theme.hpp"

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kAppMenu {"##appMenu"};
        constexpr auto kMenuPadding {ImVec2 {8.0F, 8.0F}};
        constexpr auto kMenuSpacing {ImVec2 {10.0F, 6.0F}};

        void DrawMenuItem(const char *label, const char *shortcut, const Command value, Command &command, const bool isEnabled = true)
        {
            if (ImGui::MenuItem(label, shortcut, false, isEnabled))
            {
                command = value;
            }
        }
    }

    Command PollShortcuts()
    {
        constexpr auto kRoute {ImGuiInputFlags_RouteGlobal};

        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_N, kRoute))
        {
            return Command::newProject;
        }

        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_O, kRoute))
        {
            return Command::openProject;
        }

        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S, kRoute))
        {
            return Command::saveAs;
        }

        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, kRoute))
        {
            return Command::save;
        }

        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_E, kRoute))
        {
            return Command::exportAtlas;
        }

        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_1, kRoute))
        {
            return Command::showAtlas;
        }

        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_2, kRoute))
        {
            return Command::showSprites;
        }

        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_3, kRoute))
        {
            return Command::showSlices;
        }

        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_D, kRoute))
        {
            return Command::toggleDisabled;
        }

        if (ImGui::Shortcut(ImGuiKey_F5, kRoute))
        {
            return Command::refreshFolders;
        }

        if (ImGui::Shortcut(ImGuiKey_F1, kRoute))
        {
            return Command::showShortcuts;
        }

        return Command::none;
    }

    void OpenAppMenu()
    {
        ImGui::OpenPopup(kAppMenu);
    }

    void DrawAppMenu(const Document &doc, Command &command)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, kMenuPadding);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, kMenuSpacing);

        if (ImGui::BeginPopup(kAppMenu))
        {
            DrawMenuItem("New project", "Ctrl+N", Command::newProject, command);
            DrawMenuItem("Open project...", "Ctrl+O", Command::openProject, command);
            DrawMenuItem("Save", "Ctrl+S", Command::save, command);
            DrawMenuItem("Save as...", "Ctrl+Shift+S", Command::saveAs, command);
            DrawMenuItem("Export sprite sheet", "Ctrl+E", Command::exportAtlas, command, static_cast<bool>(doc.GetBuilt()));
            ImGui::Separator();
            DrawMenuItem("Atlas view", "Ctrl+1", Command::showAtlas, command);
            DrawMenuItem("Sprites view", "Ctrl+2", Command::showSprites, command);
            DrawMenuItem("9-slice view", "Ctrl+3", Command::showSlices, command);
            ImGui::Separator();
            DrawMenuItem("Add smart folder...", nullptr, Command::addFolder, command);
            DrawMenuItem("Refresh folders", "F5", Command::refreshFolders, command);
            DrawMenuItem("Reset layout", nullptr, Command::resetLayout, command);

            if (ImGui::MenuItem("Dark mode", nullptr, GetCurrentTheme() == Theme::dark))
            {
                command = Command::toggleTheme;
            }

            ImGui::Separator();
            DrawMenuItem("Keyboard shortcuts", "F1", Command::showShortcuts, command);
            DrawMenuItem("Copy the project page link", nullptr, Command::copyLink, command);
            DrawMenuItem("About PixelPack", nullptr, Command::showAbout, command);
            ImGui::Separator();
            DrawMenuItem("Quit", nullptr, Command::quit, command);
            ImGui::EndPopup();
        }

        ImGui::PopStyleVar(2);
    }
}
