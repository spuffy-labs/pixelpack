#pragma once

#include "core/pipeline/file_tree.hpp"
#include "core/project/project.hpp"
#include "gui/app/command.hpp"
#include "gui/app/selection.hpp"
#include "gui/panels/sprite_search.hpp"
#include <imgui.h>
#include <filesystem>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace pixelpack::gui
{
    inline constexpr auto kTreeLabelIndent {24.0F};
    inline constexpr auto kBadgeGap {10.0F};

    struct TreeContext
    {
        bool isSelectable {false};
        bool isRowHovered {false};
        const ProjectSettings &settings;
        const std::map<std::filesystem::path, RuleCounts> &counts;
        Selection &selection;
        const std::optional<std::filesystem::path> &reveal;
        const SpriteFilter &filter;
        std::span<const std::filesystem::path> order {};
        std::vector<std::filesystem::path> &rows;
        Command &command;
    };

    [[nodiscard]] bool IsRevealInside(const TreeContext &context, const std::filesystem::path &dir);
    void SelectRow(const std::filesystem::path &path, const bool shouldOpen, TreeContext &context);
    void DrawRuleBadges(const TreeContext &context, const std::filesystem::path &path, const bool isFolder, const bool isOpen, const bool isSelected, const ImVec2 rowMin, const ImVec2 rowMax, const float rightInset, const float minX);
    void DrawSpriteTree(const FileTree &tree, const std::filesystem::path &dir, TreeContext &context);
    void DrawMatches(const FileTree &tree, const std::filesystem::path &dir, const std::string &prefix, TreeContext &context);
}
