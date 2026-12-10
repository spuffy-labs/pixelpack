#pragma once

#include "gui/app/document.hpp"
#include <imgui_internal.h>

namespace pixelpack::gui
{
    void DrawStatusBar(const ImRect &rect, const Document &doc);
}
