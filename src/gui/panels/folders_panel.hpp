#pragma once

#include "gui/app/command.hpp"
#include "gui/app/document.hpp"
#include "gui/app/folder_snapshot.hpp"
#include "gui/app/selection.hpp"
#include "gui/app/view.hpp"
#include "gui/panels/sprite_search.hpp"
#include <imgui_internal.h>
#include <cstddef>
#include <filesystem>
#include <map>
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

        void UpdateCounts(const Document &doc);
        void DrawSearch();
        void DrawMatchesBar(const std::vector<FolderView> &folders, const SpriteFilter &spriteFilter, Selection &selection, const bool isSelectable);

        int revealFrames {0};
        std::size_t countedFilesRevision {0};
        bool hasCounts {false};
        SpriteProperty property {SpriteProperty::all};
        std::string filter {};
        DisabledSprites countedDisabled {};
        SpriteScales countedScales {};
        SpriteSlices countedSlices {};
        std::map<std::filesystem::path, RuleCounts> counts {};
        std::vector<std::filesystem::path> rows {};
        std::vector<std::filesystem::path> previousRows {};
        std::optional<std::filesystem::path> reveal {};
        std::optional<std::filesystem::path> removal {};
    };
}
