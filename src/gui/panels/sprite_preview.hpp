#pragma once

#include "gui/app/sprite_images.hpp"
#include <imgui.h>

namespace pixelpack::gui
{
    void DrawSpriteImage(ImDrawList *const drawList, const SpriteImage &image, const ImVec2 min, const ImVec2 max);
    void DrawSpritePlaceholder(ImDrawList *const drawList, const SpriteImage &image, const ImVec2 min, const ImVec2 max);
}
