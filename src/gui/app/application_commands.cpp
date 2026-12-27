#include "gui/app/application.hpp"
#include "gui/app/preferences.hpp"
#include "core/utf8.hpp"
#include "gui/platform/links.hpp"
#include <algorithm>
#include <span>
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        void ToggleTheme(Preferences &preferences)
        {
            SetTheme(GetCurrentTheme() == Theme::dark ? Theme::light : Theme::dark);
            preferences.theme = GetCurrentTheme();
            SavePreferences(preferences);
        }

        void ToggleDisabled(Document &doc, const std::span<const std::filesystem::path> paths)
        {
            const auto IsDisabled = [&doc](const auto &path)
            {
                return IsSpriteDisabled(doc.GetSettings().disabledSprites, path);
            };

            if (!paths.empty())
            {
                doc.SetSpriteDisabled(paths, !std::ranges::all_of(paths, IsDisabled));
            }
        }

        void CopyRepositoryLink(Document &doc)
        {
            ImGui::SetClipboardText(GetLinkUrl(Link::repository));
            doc.SetStatus("Link copied to the clipboard", false);
        }

        void FollowLink(Document &doc, const Link link)
        {
            if (OpenLink(link))
            {
                return;
            }

            ImGui::SetClipboardText(GetLinkUrl(link));
            doc.SetStatus("Cannot open the browser, the link was copied to the clipboard", true);
        }
    }

    std::span<const std::filesystem::path> Application::GetDisableTargets() const
    {
        if (view != View::atlas)
        {
            return selection.GetPaths();
        }

        const auto &hovered {atlasPanel.GetHoveredPath()};
        return hovered ? std::span {&*hovered, 1} : std::span<const std::filesystem::path> {};
    }

    void Application::Dispatch(const Command command)
    {
        if (dialog.IsOpen())
        {
            return;
        }

        switch (command)
        {
        case Command::none: return;
        case Command::newProject: return RunGuarded(command);
        case Command::openProject: return RunGuarded(command);
        case Command::quit: return RunGuarded(command);
        case Command::save: return Save();
        case Command::saveAs: return SaveAs();
        case Command::exportAtlas: return Export();
        case Command::addFolder: return ChooseFolder();
        case Command::refreshFolders: return doc.CheckDisk();
        case Command::showShortcuts: return popups.Open(Popups::Kind::shortcuts);
        case Command::showAbout: return popups.Open(Popups::Kind::about);
        case Command::showCredits: return popups.Open(Popups::Kind::credits);
        case Command::checkUpdates: return updateCheck.Start();
        case Command::openReleases: return FollowLink(doc, Link::releases);
        case Command::openSupport: return FollowLink(doc, Link::support);
        case Command::copyLink: return CopyRepositoryLink(doc);
        case Command::resetLayout: shouldResetLayout = true; return;
        case Command::showAtlas: view = View::atlas; return;
        case Command::showSprites: view = View::sprites; return;
        case Command::showSlices: view = View::slices; return;
        case Command::removeFolder: return AskFolderRemoval();
        case Command::toggleTheme: return ToggleTheme(preferences);
        case Command::toggleDisabled: return ToggleDisabled(doc, GetDisableTargets());
        case Command::undoDisabled: return doc.UndoDisabled();
        }

        std::unreachable();
    }

    void Application::RunGuarded(const Command command, const std::filesystem::path &path)
    {
        if (!doc.IsDirty())
        {
            Execute(command, path);
            return;
        }

        pendingCommand = command;
        pendingPath = path;
        popups.Open(Popups::Kind::unsaved);
    }

    void Application::Execute(const Command command, const std::filesystem::path &path)
    {
        switch (command)
        {
        case Command::newProject:
            selection.Reset();
            doc.CreateNew();
            return;
        case Command::openProject:
            path.empty() ? ChooseProjectToOpen() : OpenProject(path);
            return;
        case Command::exportAtlas:
            doc.Export();
            return;
        case Command::quit:
            shouldQuit = true;
            return;
        default:
            return;
        }
    }

    void Application::ResolveUnsaved(const Popups::Choice choice)
    {
        const auto command {std::exchange(pendingCommand, Command::none)};
        const auto path {std::exchange(pendingPath, std::filesystem::path {})};

        if (choice == Popups::Choice::discard)
        {
            return Execute(command, path);
        }

        if (choice == Popups::Choice::save)
        {
            return Save(command, path);
        }
    }

    void Application::OpenProject(const std::filesystem::path &path)
    {
        if (doc.Open(path))
        {
            selection.Reset();
        }
    }

    void Application::AskFolderRemoval()
    {
        auto path {foldersPanel.TakeRemoval()};

        if (!path)
        {
            return;
        }

        folderToRemove = std::move(*path);
        popups.AskRemoveFolder(ConvertToUtf8(folderToRemove.filename().empty() ? folderToRemove : folderToRemove.filename()));
    }

    void Application::RemoveFolder()
    {
        const auto &folders {doc.GetFolders()};
        const auto found {std::ranges::find(folders, std::exchange(folderToRemove, {}), &FolderView::path)};

        if (found != folders.end())
        {
            doc.RemoveFolder(static_cast<std::size_t>(found - folders.begin()));
        }
    }

    void Application::Export()
    {
        doc.GetPath() ? doc.Export() : SaveAs(Command::exportAtlas);
    }
}
