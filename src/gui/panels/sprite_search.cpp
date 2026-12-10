#include "gui/panels/sprite_search.hpp"
#include "core/utf8.hpp"
#include <algorithm>
#include <cctype>

namespace pixelpack::gui
{
    bool IsMatch(const std::string &relative, const std::string &filter)
    {
        return ConvertToLowercase(relative).contains(filter);
    }

    bool HasMatch(const FileTree &tree, const std::string &prefix, const std::string &filter)
    {
        const auto IsFileMatch = [&prefix, &filter](const auto &file)
        {
            return IsMatch(prefix + file, filter);
        };

        const auto HasFolderMatch = [&prefix, &filter](const auto &folder)
        {
            return HasMatch(folder, prefix + folder.name + '/', filter);
        };

        return std::ranges::any_of(tree.files, IsFileMatch) || std::ranges::any_of(tree.folders, HasFolderMatch);
    }

    std::string ConvertToLowercase(const std::string_view text)
    {
        std::string result {text};
        
        const auto ToLower = [](const unsigned char character)
        {
            return static_cast<char>(std::tolower(character));
        };

        std::ranges::transform(result, result.begin(), ToLower);
        return result;
    }

    void CollectMatches(const FileTree &tree, const std::filesystem::path &dir, const std::string &prefix, const std::string &filter, std::vector<std::filesystem::path> &matches)
    {
        for (const auto &folder : tree.folders)
        {
            CollectMatches(folder, dir / ConvertFromUtf8(folder.name), prefix + folder.name + '/', filter, matches);
        }

        for (const auto &file : tree.files)
        {
            if (IsMatch(prefix + file, filter))
            {
                matches.push_back(dir / ConvertFromUtf8(file));
            }
        }
    }
}
