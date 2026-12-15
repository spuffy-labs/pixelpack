#pragma once

#include "core/option.hpp"
#include "core/pipeline/file_tree.hpp"
#include "core/project/project.hpp"
#include <array>
#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace pixelpack::gui
{
    enum class SpriteProperty
    {
        all,
        disabled,
        scaled,
        nineSlice
    };

    inline constexpr std::array kSpriteProperties
    {
        Option<SpriteProperty> {SpriteProperty::all, {}, "All sprites", "Every sprite"},
        Option<SpriteProperty> {SpriteProperty::disabled, {}, "Disabled", "Sprites left out of the atlas, by their own rule or by their folder"},
        Option<SpriteProperty> {SpriteProperty::scaled, {}, "Scaled", "Sprites with a scale other than 1, of their own or of their folder"},
        Option<SpriteProperty> {SpriteProperty::nineSlice, {}, "9-slice", "Sprites with a 9-slice, of their own or of their folder, even when the data format cannot describe it"}
    };

    struct SpriteFilter
    {
        SpriteProperty property {SpriteProperty::all};
        std::string text {};
        const ProjectSettings &settings;

        [[nodiscard]] bool IsActive() const noexcept
        {
            return property != SpriteProperty::all || !text.empty();
        }
    };

    struct RuleCounts
    {
        std::size_t disabled {0};
        std::size_t scaled {0};
        std::size_t sliced {0};
    };

    [[nodiscard]] std::size_t CountMatches(const SpriteFilter &filter, const FileTree &tree, const std::filesystem::path &dir, const std::string &prefix);
    [[nodiscard]] bool HasProperty(const ProjectSettings &settings, const std::filesystem::path &path, const SpriteProperty property);
    [[nodiscard]] bool IsMatch(const SpriteFilter &filter, const std::filesystem::path &path, const std::string &relative);
    [[nodiscard]] RuleCounts CountRules(const ProjectSettings &settings, const FileTree &tree, const std::filesystem::path &dir, std::map<std::filesystem::path, RuleCounts> &counts);
    [[nodiscard]] std::string ConvertToLowercase(const std::string_view text);
    void CollectMatches(const SpriteFilter &filter, const FileTree &tree, const std::filesystem::path &dir, const std::string &prefix, std::vector<std::filesystem::path> &matches);
}
