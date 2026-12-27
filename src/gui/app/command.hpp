#pragma once

namespace pixelpack::gui
{
    enum class Command
    {
        none,
        newProject,
        openProject,
        save,
        saveAs,
        exportAtlas,
        addFolder,
        refreshFolders,
        quit,
        showShortcuts,
        showAbout,
        showCredits,
        checkUpdates,
        openReleases,
        openSupport,
        copyLink,
        resetLayout,
        showAtlas,
        showSprites,
        showSlices,
        toggleTheme,
        removeFolder,
        toggleDisabled,
        undoDisabled,
    };
}
