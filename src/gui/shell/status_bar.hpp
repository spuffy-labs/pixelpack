#pragma once

#include "gui/app/command.hpp"
#include "gui/app/document.hpp"
#include <imgui_internal.h>

namespace pixelpack::gui
{
    [[nodiscard]] Command DrawStatusBar(const ImRect &rect, const Document &doc);
}
