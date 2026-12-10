#pragma once

#include "gui/app/command.hpp"
#include "gui/app/document.hpp"

namespace pixelpack::gui
{
    [[nodiscard]] Command PollShortcuts();
    void OpenAppMenu();
    void DrawAppMenu(const Document &doc, Command &command);
}
