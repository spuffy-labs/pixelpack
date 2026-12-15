#pragma once

#include "gui/app/document.hpp"
#include "gui/app/selection.hpp"
#include "gui/app/sprite_images.hpp"
#include "gui/app/view.hpp"
#include <imgui_internal.h>
#include <array>
#include <filesystem>
#include <span>
#include <string>

namespace pixelpack::gui
{
    class SpriteSettingsPanel
    {
    public:

        void Draw(const ImRect &rect, Document &doc, Selection &selection, SpriteImages &images, const View view);

    private:

        [[nodiscard]] bool DrawHeader(const Document &doc, Selection &selection, SpriteImages &images);
        void DrawSpriteSections(Document &doc, const std::span<const std::filesystem::path> paths);
        void DrawSliceSections(Document &doc, const std::span<const std::filesystem::path> paths, SpriteImages &images);
        void DrawDisabled(Document &doc, const std::span<const std::filesystem::path> paths);
        void DrawScale(Document &doc, const std::span<const std::filesystem::path> paths);
        void DrawSlice(Document &doc, const std::span<const std::filesystem::path> paths, SpriteImages &images);
        void DrawSlicePadding(Document &doc, const std::span<const std::filesystem::path> paths, SpriteImages &images);

        std::string scaleText {};
        std::array<std::string, 4> borderTexts {};
        std::array<std::string, 4> paddingTexts {};
        std::array<std::string, 2> middleTexts {};
    };
}
