#pragma once

#include "gui/app/command.hpp"
#include "gui/app/document.hpp"
#include "gui/app/view.hpp"
#include <imgui_internal.h>

namespace pixelpack::gui
{
    [[nodiscard]] Command DrawTopBar(const ImRect &rect, const Document &doc, const View view);
}
