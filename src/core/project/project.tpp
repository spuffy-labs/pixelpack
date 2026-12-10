#pragma once

#include "core/project/project.hpp"

namespace pixelpack
{
    template <typename T>
    std::map<std::filesystem::path, T>::const_iterator FindSpriteRule(const std::map<std::filesystem::path, T> &rules, const std::filesystem::path &path)
    {
        if (rules.empty())
        {
            return rules.end();
        }

        for (auto current {MakeSpriteKey(path)}; ; current = current.parent_path())
        {
            if (const auto found {rules.find(current)}; found != rules.end())
            {
                return found;
            }

            if (current == current.parent_path())
            {
                return rules.end();
            }
        }
    }
}
