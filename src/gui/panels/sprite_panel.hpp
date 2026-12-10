#pragma once

#include "gui/app/document.hpp"
#include "gui/app/selection.hpp"
#include "gui/app/sprite_images.hpp"
#include <imgui.h>
#include <imgui_internal.h>
#include <filesystem>
#include <span>
#include <string>

namespace pixelpack::gui
{
    class SpritePanel
    {
    public:

        void Draw(const ImRect &rect, const Document &doc, Selection &selection, SpriteImages &images);

    private:

        void DrawContent(const Document &doc, Selection &selection, SpriteImages &images);
        void DrawSingle(const Document &doc, const std::filesystem::path &path, SpriteImages &images);
        void DrawSingleHeader(const std::filesystem::path &path, const std::string &details);
        void UpdateSingleView(const ImGuiIO &io, const ImVec2 size, const ImVec2 available, const bool isHovered);
        void SetZoom(const float value);
        void DrawZoomBar();
        void DrawGrid(const Document &doc, const std::span<const std::filesystem::path> order, Selection &selection, SpriteImages &images);

        float zoom {1.0F};
        bool isFit {true};
        bool isPanning {false};
        std::filesystem::path shown {};
    };
}
