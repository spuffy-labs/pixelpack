#pragma once

#include "core/pipeline/file_tree.hpp"
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace pixelpack::gui
{
    [[nodiscard]] bool IsMatch(const std::string &relative, const std::string &filter);
    [[nodiscard]] bool HasMatch(const FileTree &tree, const std::string &prefix, const std::string &filter);
    [[nodiscard]] std::string ConvertToLowercase(const std::string_view text);
    void CollectMatches(const FileTree &tree, const std::filesystem::path &dir, const std::string &prefix, const std::string &filter, std::vector<std::filesystem::path> &matches);
}
