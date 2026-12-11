#pragma once

#include "gui/app/command.hpp"
#include "gui/app/document.hpp"
#include "gui/app/folder_snapshot.hpp"
#include "gui/app/selection.hpp"
#include "gui/app/view.hpp"
#include <imgui_internal.h>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace pixelpack::gui
{
    class FoldersPanel
    {
    public:

        [[nodiscard]] Command Draw(const ImRect &rect, Document &doc, Selection &selection, const View view);
        [[nodiscard]] std::optional<std::filesystem::path> TakeRemoval();

    private:

        void DrawMatchesBar(const std::vector<FolderView> &folders, const std::string &loweredFilter, Selection &selection, const bool isSelectable);

        int revealFrames {0};
        std::string filter {};
        std::vector<std::filesystem::path> rows {};
        std::vector<std::filesystem::path> previousRows {};
        std::optional<std::filesystem::path> reveal {};
        std::optional<std::filesystem::path> removal {};
    };
}
