#pragma once

#include "core/project/project.hpp"
#include <expected>
#include <limits>
#include <span>
#include <string>
#include <string_view>
#include <variant>

namespace pixelpack
{
    enum class SettingKind
    {
        integer,
        boolean,
        text
    };

    inline constexpr auto kNoMaximum {std::numeric_limits<int>::max()};

    using SettingValue = std::variant<int, bool, std::string>;
    using SettingAssigner = std::expected<void, std::string> (*)(ProjectSettings &, const SettingValue &);
    using SettingReader = SettingValue (*)(const ProjectSettings &);
    using SettingFilter = bool (*)(const ProjectSettings &) noexcept;

    struct Setting
    {
        int min {0};
        int max {kNoMaximum};
        SettingKind kind {SettingKind::integer};
        std::string_view key {};
        std::string_view help {};
        SettingAssigner assign {nullptr};
        SettingReader read {nullptr};
        SettingFilter isSaved {nullptr};
    };

    [[nodiscard]] const Setting *FindSetting(const std::string_view key) noexcept;
    [[nodiscard]] std::span<const Setting> GetSettings() noexcept;
    [[nodiscard]] std::expected<void, std::string> ApplySetting(const Setting &setting, ProjectSettings &settings, const SettingValue &value);
}
