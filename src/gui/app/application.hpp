#pragma once

#include "gui/app/command.hpp"
#include "gui/app/document.hpp"
#include "gui/app/preferences.hpp"
#include "gui/app/selection.hpp"
#include "gui/app/sprite_images.hpp"
#include "gui/app/update_check.hpp"
#include "gui/app/view.hpp"
#include "gui/panels/atlas_panel.hpp"
#include "gui/panels/folders_panel.hpp"
#include "gui/panels/settings_panel.hpp"
#include "gui/panels/slice_panel.hpp"
#include "gui/panels/sprite_panel.hpp"
#include "gui/panels/sprite_settings_panel.hpp"
#include "gui/platform/file_dialogs.hpp"
#include "gui/platform/gl_texture.hpp"
#include "gui/shell/panes.hpp"
#include "gui/shell/popups.hpp"
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace pixelpack::gui
{
    class Application
    {
    public:

        [[nodiscard]] bool RequestQuit();
        [[nodiscard]] bool ShouldQuit() const noexcept;
        [[nodiscard]] const Preferences &GetPreferences() const noexcept;
        [[nodiscard]] std::string GetWindowTitle() const;
        void Draw();
        void OnDrop(const std::vector<std::filesystem::path> &paths);
        void OnFocus();

    private:

        enum class Prompt
        {
            none,
            addFolder,
            openProject,
            saveProject
        };

        [[nodiscard]] std::filesystem::path GetStartDir() const;
        [[nodiscard]] std::span<const std::filesystem::path> GetDisableTargets() const;
        void HandleInput();
        void DrawPanes(const PaneRects &rects);
        void DrawPopups();
        void Dispatch(const Command command);
        void RunGuarded(const Command command, const std::filesystem::path &path = {});
        void Execute(const Command command, const std::filesystem::path &path);
        void ResolveUnsaved(const Popups::Choice choice);
        void OpenProject(const std::filesystem::path &path);
        void AskFolderRemoval();
        void RemoveFolder();
        void Export();
        void FinishPrompt(const Prompt mode, const std::optional<std::filesystem::path> &path);
        void FinishSave(const std::optional<std::filesystem::path> &path);
        void ChooseProjectToOpen();
        void ChooseFolder();
        void Save(const Command then = Command::none, const std::filesystem::path &path = {});
        void SaveAs(const Command then = Command::none, const std::filesystem::path &path = {});

        bool shouldQuit {false};
        bool shouldResetLayout {false};
        Document doc {};
        Preferences preferences {LoadPreferences()};
        Selection selection {};
        SpriteImages spriteImages {};
        FoldersPanel foldersPanel {};
        AtlasPanel atlasPanel {};
        SettingsPanel settingsPanel {};
        SpritePanel spritePanel {};
        SlicePanel slicePanel {};
        SpriteSettingsPanel spriteSettingsPanel {};
        Popups popups {};
        Panes panes {};
        GlTexture paper {};
        FileDialog dialog {};
        UpdateCheck updateCheck {};
        Command pendingCommand {Command::none};
        std::filesystem::path pendingPath {};
        std::filesystem::path folderToRemove {};
        Prompt prompt {Prompt::none};
        View view {View::atlas};
    };
}
