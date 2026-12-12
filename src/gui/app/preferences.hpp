#pragma once

#include "gui/widgets/theme.hpp"

namespace pixelpack::gui
{
    struct Preferences
    {
        bool isMaxSizeLinked {false};
        Theme theme {Theme::light};
    };

    [[nodiscard]] Preferences LoadPreferences();
    void SavePreferences(const Preferences &preferences);
}
