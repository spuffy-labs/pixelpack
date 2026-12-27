#include "gui/shell/info_bar.hpp"
#include "core/version.hpp"
#include "gui/platform/links.hpp"
#include "gui/shell/panes.hpp"
#include "gui/widgets/theme.hpp"
#include "gui/widgets/widgets.hpp"
#include <algorithm>
#include <format>
#include <string>
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kBarPadding {ImVec2 {18.0F, 0.0F}};
        constexpr auto kItemGap {18.0F};
        constexpr auto kNoteGap {8.0F};
        constexpr auto kCreditsLabel {"Credits"};
        constexpr auto kSupportLabel {"Support PixelPack"};
        constexpr auto kCheckTooltip {"Ask GitHub for the latest release. PixelPack connects only when you click here."};

        struct UpdateLine
        {
            Command command {Command::none};
            std::string note {};
            std::string link {};
            std::string tooltip {};
        };

        [[nodiscard]] UpdateLine MakeUpdateLine(const UpdateCheck &updateCheck)
        {
            switch (updateCheck.GetStatus())
            {
            case UpdateStatus::idle: return {.command = Command::checkUpdates, .link = "Check for updates", .tooltip = kCheckTooltip};
            case UpdateStatus::checking: return {.note = "Checking for updates..."};
            case UpdateStatus::current: return {.command = Command::checkUpdates, .note = "You have the latest version", .link = "Check again", .tooltip = kCheckTooltip};
            case UpdateStatus::available: return {.command = Command::openReleases, .link = std::format("Version {} is available", updateCheck.GetLatestVersion()), .tooltip = GetLinkUrl(Link::releases)};
            case UpdateStatus::failed: return {.command = Command::checkUpdates, .note = updateCheck.GetError(), .link = "Try again", .tooltip = kCheckTooltip};
            }

            std::unreachable();
        }

        void DrawBarLink(const char *const label, const char *const tooltip, const Command value, Command &command)
        {
            if (DrawLink(label))
            {
                command = value;
            }

            ImGui::SetItemTooltip("%s", tooltip);
        }

        void DrawUpdateLine(const UpdateLine &line, Command &command)
        {
            if (!line.note.empty())
            {
                ImGui::SameLine(0.0F, kItemGap);
                ImGui::TextUnformatted(line.note.c_str());
            }

            if (!line.link.empty())
            {
                ImGui::SameLine(0.0F, line.note.empty() ? kItemGap : kNoteGap);
                DrawBarLink(line.link.c_str(), line.tooltip.c_str(), line.command, command);
            }
        }

        void DrawProjectLinks(Command &command)
        {
            const auto width {ImGui::CalcTextSize(kCreditsLabel).x + kItemGap + ImGui::CalcTextSize(kSupportLabel).x};
            const auto x {ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x - width};

            ImGui::SameLine(0.0F, kItemGap);
            ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), x));
            DrawBarLink(kCreditsLabel, "The people and the libraries behind PixelPack", Command::showCredits, command);
            ImGui::SameLine(0.0F, kItemGap);
            DrawBarLink(kSupportLabel, GetLinkUrl(Link::support), Command::openSupport, command);
        }
    }

    Command DrawInfoBar(const ImRect &rect, const UpdateCheck &updateCheck)
    {
        auto command {Command::none};

        if (BeginPane("##infoBar", rect, kBarPadding, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
        {
            ImGui::PushFont(GetFonts().body, kSmallTextSize);
            ImGui::PushStyleColor(ImGuiCol_Text, GetColors().mutedInk);
            ImGui::SetCursorPosY((rect.GetHeight() - ImGui::GetFontSize()) / 2.0F);
            ImGui::TextUnformatted(std::format("PixelPack {}", GetVersion()).c_str());
            DrawUpdateLine(MakeUpdateLine(updateCheck), command);
            DrawProjectLinks(command);
            ImGui::PopStyleColor();
            ImGui::PopFont();
        }

        EndPane();
        return command;
    }
}
