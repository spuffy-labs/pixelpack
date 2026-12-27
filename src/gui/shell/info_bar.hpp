#pragma once

#include "gui/app/command.hpp"
#include "gui/app/update_check.hpp"
#include <imgui_internal.h>

namespace pixelpack::gui
{
    [[nodiscard]] Command DrawInfoBar(const ImRect &rect, const UpdateCheck &updateCheck);
}
