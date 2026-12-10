#pragma once

#include "gui/widgets/widgets.hpp"

namespace pixelpack::gui
{
    template <typename T, std::size_t N>
    bool DrawOptionCombo(const char *const label, const char *const id, const std::array<Option<T>, N> &options, T &value, const char *const tooltip, const std::predicate<T> auto &IsVisible)
    {
        const auto previous {value};

        BeginField(label);

        if (BeginInkCombo(id, FindOption(options, value).label))
        {
            for (const auto &option : options)
            {
                if (!IsVisible(option.value))
                {
                    continue;
                }

                if (DrawComboItem(option.label, option.value == value))
                {
                    value = option.value;
                }

                ImGui::SetItemTooltip("%s", option.hint);
            }

            EndInkCombo();
        }

        ImGui::SetItemTooltip("%s", tooltip);
        return value != previous;
    }

    template <typename T, std::size_t N>
    bool DrawOptionCombo(const char *const label, const char *const id, const std::array<Option<T>, N> &options, T &value, const char *const tooltip)
    {
        return DrawOptionCombo(label, id, options, value, tooltip, [](const T)
        {
            return true;
        });
    }
}
