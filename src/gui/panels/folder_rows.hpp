#pragma once

#include "gui/app/document.hpp"
#include "gui/app/folder_snapshot.hpp"
#include "gui/panels/sprite_tree.hpp"
#include <cstddef>
#include <filesystem>
#include <optional>
#include <vector>

namespace pixelpack::gui
{
    [[nodiscard]] std::optional<std::size_t> DrawFolderRows(const std::vector<FolderView> &folders, const std::filesystem::path &projectDir, TreeContext &context);
}
