#include "gui/app/application.hpp"
#include "core/utf8.hpp"
#include "gui/shell/info_bar.hpp"
#include "gui/shell/menus.hpp"
#include "gui/shell/status_bar.hpp"
#include "gui/shell/top_bar.hpp"
#include "gui/widgets/theme.hpp"
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        [[nodiscard]] bool IsProjectFile(const std::filesystem::path &path)
        {
            return path.extension() == kProjectExtension;
        }

        [[nodiscard]] std::optional<std::filesystem::path> ParseTypedPath(const std::string &text)
        {
            return text.empty() ? std::nullopt : std::optional {ConvertFromUtf8(text)};
        }
    }

    bool Application::RequestQuit()
    {
        if (!doc.IsDirty())
        {
            shouldQuit = true;
            return true;
        }

        RunGuarded(Command::quit);
        return false;
    }

    bool Application::ShouldQuit() const noexcept
    {
        return shouldQuit;
    }

    const Preferences &Application::GetPreferences() const noexcept
    {
        return preferences;
    }

    std::string Application::GetWindowTitle() const
    {
        return doc.GetName() + (doc.IsDirty() ? " * - PixelPack" : " - PixelPack");
    }

    void Application::Draw()
    {
        if (const auto pick {dialog.Poll()}; pick.isFinished)
        {
            FinishPrompt(std::exchange(prompt, Prompt::none), pick.path);
        }

        updateCheck.Update();
        HandleInput();
        DrawPaper(paper);

        const auto rects {panes.Arrange(std::exchange(shouldResetLayout, false))};
        DrawPanes(rects);
        Dispatch(DrawStatusBar(rects.status, doc));
        Dispatch(DrawInfoBar(rects.info, updateCheck));
        panes.DrawRules(rects);
        DrawPopups();
        doc.Update();
    }

    void Application::OnDrop(const std::vector<std::filesystem::path> &paths)
    {
        if (dialog.IsOpen() || doc.IsExporting())
        {
            return;
        }

        for (const auto &path : paths)
        {
            if (std::filesystem::is_directory(path))
            {
                doc.AddFolder(path);
                continue;
            }

            if (IsProjectFile(path))
            {
                RunGuarded(Command::openProject, path);
                return;
            }

            doc.SetStatus("drop folders of images or a .pixp project file", true);
        }
    }

    void Application::OnFocus()
    {
        doc.CheckDisk();
    }

    void Application::HandleInput()
    {
        if (ImGui::GetTopMostAndVisiblePopupModal())
        {
            return;
        }

        Dispatch(PollShortcuts());

        if (!ImGui::IsAnyItemActive() && ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        {
            selection.Clear();
        }
    }

    void Application::DrawPanes(const PaneRects &rects)
    {
        atlasPanel.Sync(doc);
        Dispatch(DrawTopBar(rects.top, doc, view));
        Dispatch(foldersPanel.Draw(rects.folders, doc, selection, view));

        if (view != View::slices)
        {
            slicePanel.CommitDraft(doc);
        }

        if (view == View::atlas)
        {
            Dispatch(atlasPanel.Draw(rects.atlas, doc, selection));
            settingsPanel.Draw(rects.settings, doc, preferences);
            return;
        }

        spriteImages.Sync(doc);
        view == View::slices ? slicePanel.Draw(rects.atlas, doc, selection, spriteImages) : spritePanel.Draw(rects.atlas, doc, selection, spriteImages);
        spriteSettingsPanel.Draw(rects.settings, doc, selection, spriteImages, view);
    }

    void Application::DrawPopups()
    {
        const auto result {popups.Draw(doc.GetName(), dialog.IsOpen(), doc.GetExportProgress())};

        if (result.unsaved != Popups::Choice::none)
        {
            ResolveUnsaved(result.unsaved);
        }

        if (result.isFolderRemoved)
        {
            RemoveFolder();
        }

        if (result.path)
        {
            return FinishPrompt(std::exchange(prompt, Prompt::none), ParseTypedPath(*result.path));
        }

        if (result.wasPathClosed && prompt != Prompt::none)
        {
            return FinishPrompt(std::exchange(prompt, Prompt::none), std::nullopt);
        }
    }
}
