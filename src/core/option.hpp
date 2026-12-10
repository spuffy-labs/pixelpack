#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <string>
#include <string_view>

namespace pixelpack
{
    template <typename T>
    struct Option
    {
        T value {};
        std::string_view name {};
        const char *label {""};
        const char *hint {""};
    };

    template <typename T, std::size_t N>
    [[nodiscard]] const Option<T> &FindOption(const std::array<Option<T>, N> &options, const T value) noexcept;
    template <typename T, std::size_t N>
    [[nodiscard]] std::expected<T, std::string> ParseOption(const std::array<Option<T>, N> &options, const std::string_view name, const std::string_view what);
}

#include "core/option.tpp"
