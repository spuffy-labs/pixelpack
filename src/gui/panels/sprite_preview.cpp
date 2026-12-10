#include "gui/panels/sprite_preview.hpp"
#include "gui/widgets/theme.hpp"
#include "gui/widgets/widgets.hpp"
#include <cmath>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kSpinnerRadius {9.0F};
    }

    void DrawSpriteImage(ImDrawList *const drawList, const SpriteImage &image, const ImVec2 min, const ImVec2 max)
    {
        BeginTextureSampling(drawList);
        drawList->AddImage(ImTextureRef {image.texture}, min, max);
        EndTextureSampling(drawList);
    }

    void DrawSpritePlaceholder(ImDrawList *const drawList, const SpriteImage &image, const ImVec2 min, const ImVec2 max)
    {
        const auto center {ImVec2 {(min.x + max.x) / 2.0F, (min.y + max.y) / 2.0F}};

        if (!image.isFailed)
        {
            DrawSpinner(center, kSpinnerRadius);
            return;
        }

        const auto text {"Can't read the image"};
        const auto size {ImGui::CalcTextSize(text)};
        drawList->AddText(ImVec2 {std::floor(center.x - size.x / 2.0F), std::floor(center.y - size.y / 2.0F)}, ImGui::GetColorU32(GetColors().pinkInk), text);
    }
}
