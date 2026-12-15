#pragma once

#include "core/pipeline/pipeline.hpp"
#include <imgui.h>
#include <cstddef>
#include <optional>

namespace pixelpack::gui
{
    [[nodiscard]] std::optional<std::size_t> FindSpriteAt(const BuiltAtlas &built, const std::size_t sheet, const ImVec2 point, const float zoom);
    void DrawOutlines(const BuiltAtlas &built, const std::size_t sheet, const float zoom, ImDrawList *const drawList, const ImVec2 origin);
    void DrawSpriteTag(const BuiltAtlas &built, const std::size_t idx, const float zoom, const ImVec2 origin);
}
