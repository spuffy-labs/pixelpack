#pragma once

#include "core/pipeline/pipeline.hpp"
#include "gui/app/command.hpp"
#include "gui/app/document.hpp"
#include "gui/app/selection.hpp"
#include "gui/panels/sheet_layout.hpp"
#include "gui/platform/gl_texture.hpp"
#include <imgui.h>
#include <imgui_internal.h>
#include <cstddef>
#include <deque>
#include <filesystem>
#include <optional>

namespace pixelpack::gui
{
    class AtlasPanel
    {
    public:

        [[nodiscard]] const std::optional<std::filesystem::path> &GetHoveredPath() const noexcept;
        [[nodiscard]] Command Draw(const ImRect &rect, const Document &doc, Selection &selection);
        void Sync(const Document &doc);

    private:

        struct HoveredSprite
        {
            std::size_t idx {0};
            ImVec2 origin {};
        };

        [[nodiscard]] Command DrawCanvas(const BuiltAtlas &built, Selection &selection);
        [[nodiscard]] std::optional<HoveredSprite> DrawSheets(const BuiltAtlas &built, const SheetFlow &flow, const ImVec2 base, const float headerH);
        void ZoomBy(const float factor);
        void SetZoom(const float value);
        void DrawControls();
        void DrawZoomCombo();
        void ZoomAtMouse(const ImGuiIO &io);
        void UpdatePanning(const ImGuiIO &io, const bool isOverSheets);

        std::size_t revision {0};
        float zoom {1.0F};
        bool hasPreview {false};
        bool isAutoZoom {true};
        bool shouldShowOutlines {true};
        bool isPanMode {false};
        bool isPanning {false};
        std::optional<std::filesystem::path> hoveredPath {};
        std::deque<GlTexture> previews {};
    };
}
