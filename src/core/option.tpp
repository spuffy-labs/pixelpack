#pragma once

#include "core/option.hpp"
#include <algorithm>
#include <format>

namespace pixelpack
{
    template <typename T, std::size_t N>
    const Option<T> &FindOption(const std::array<Option<T>, N> &options, const T value) noexcept
    {
        return *std::ranges::find(options, value, &Option<T>::value);
    }

    template <typename T, std::size_t N>
    std::expected<T, std::string> ParseOption(const std::array<Option<T>, N> &options, const std::string_view name, const std::string_view what)
    {
        const auto found {std::ranges::find(options, name, &Option<T>::name)};

        if (found != options.end())
        {
            return found->value;
        }

        std::string names {};

        for (const auto &option : options)
        {
            names += names.empty() ? "" : ", ";
            names += option.name;
        }

        return std::unexpected(std::format("unknown {} '{}' (expected {})", what, name, names));
    }
}
