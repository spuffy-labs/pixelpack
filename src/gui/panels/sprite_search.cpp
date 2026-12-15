#include "gui/panels/sprite_search.hpp"
#include "core/utf8.hpp"
#include <algorithm>
#include <cctype>
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        [[nodiscard]] bool IsScaled(const SpriteScales &scales, const std::filesystem::path &path)
        {
            const auto rule {FindSpriteRule(scales, path)};
            return rule != scales.end() && rule->second != 1.0;
        }

        void AddCounts(RuleCounts &total, const RuleCounts &added) noexcept
        {
            total.disabled += added.disabled;
            total.scaled += added.scaled;
            total.sliced += added.sliced;
        }
    }

    bool HasProperty(const ProjectSettings &settings, const std::filesystem::path &path, const SpriteProperty property)
    {
        switch (property)
        {
        case SpriteProperty::all: return true;
        case SpriteProperty::disabled: return IsSpriteDisabled(settings.disabledSprites, path);
        case SpriteProperty::scaled: return IsScaled(settings.spriteScales, path);
        case SpriteProperty::nineSlice: return FindNineSlice(settings.spriteSlices, path).has_value();
        }

        std::unreachable();
    }

    bool IsMatch(const SpriteFilter &filter, const std::filesystem::path &path, const std::string &relative)
    {
        return ConvertToLowercase(relative).contains(filter.text)
            && HasProperty(filter.settings, path, filter.property);
    }

    bool HasMatch(const SpriteFilter &filter, const FileTree &tree, const std::filesystem::path &dir, const std::string &prefix)
    {
        const auto IsFileMatch = [&filter, &dir, &prefix](const auto &file)
        {
            return IsMatch(filter, dir / ConvertFromUtf8(file), prefix + file);
        };

        const auto HasFolderMatch = [&filter, &dir, &prefix](const auto &folder)
        {
            return HasMatch(filter, folder, dir / ConvertFromUtf8(folder.name), prefix + folder.name + '/');
        };

        return std::ranges::any_of(tree.files, IsFileMatch) || std::ranges::any_of(tree.folders, HasFolderMatch);
    }

    RuleCounts CountRules(const ProjectSettings &settings, const FileTree &tree, const std::filesystem::path &dir, std::map<std::filesystem::path, RuleCounts> &counts)
    {
        RuleCounts total {};

        for (const auto &folder : tree.folders)
        {
            AddCounts(total, CountRules(settings, folder, dir / ConvertFromUtf8(folder.name), counts));
        }

        for (const auto &file : tree.files)
        {
            const auto path {dir / ConvertFromUtf8(file)};

            AddCounts(total, {.disabled = HasProperty(settings, path, SpriteProperty::disabled) ? 1U : 0U, .scaled = HasProperty(settings, path, SpriteProperty::scaled) ? 1U : 0U, .sliced = HasProperty(settings, path, SpriteProperty::nineSlice) ? 1U : 0U});
        }

        counts.insert_or_assign(dir, total);
        return total;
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

    void CollectMatches(const SpriteFilter &filter, const FileTree &tree, const std::filesystem::path &dir, const std::string &prefix, std::vector<std::filesystem::path> &matches)
    {
        for (const auto &folder : tree.folders)
        {
            CollectMatches(filter, folder, dir / ConvertFromUtf8(folder.name), prefix + folder.name + '/', matches);
        }

        for (const auto &file : tree.files)
        {
            if (IsMatch(filter, dir / ConvertFromUtf8(file), prefix + file))
            {
                matches.push_back(dir / ConvertFromUtf8(file));
            }
        }
    }
}
