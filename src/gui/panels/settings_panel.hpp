#pragma once

#include "core/texture/texture.hpp"
#include "gui/app/document.hpp"
#include "gui/app/preferences.hpp"
#include <imgui_internal.h>
#include <map>
#include <string>

namespace pixelpack::gui
{
    class SettingsPanel
    {
    public:

        void Draw(const ImRect &rect, Document &doc, Preferences &preferences);

    private:

        void DrawTexture(Document &doc);
        void DrawLayout(Document &doc, Preferences &preferences);
        void DrawSprites(Document &doc);

        bool isAdjusted {false};
        std::string scaleText {};
        std::string paddingText {};
        std::string borderText {};
        std::string marginText {};
        std::string thresholdText {};
        std::string extrudeText {};
        std::string fixedWText {};
        std::string fixedHText {};
        std::map<TextureFormat, int> compressions {};
        PixelFormat preferredPixel {PixelFormat::rgba8888};
        PixelFormat adjustedPixel {PixelFormat::rgba8888};
    };
}
