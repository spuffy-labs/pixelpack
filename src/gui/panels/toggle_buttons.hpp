#pragma once

#include <imgui.h>

namespace pixelpack::gui
{
    [[nodiscard]] bool DrawSegmentButton(const char *const label, const bool isOn, const float height);
    void DrawHandToggle(const char *const id, bool &isOn, const ImVec2 size);
}
