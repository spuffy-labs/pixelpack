#pragma once

#include "core/image/image.hpp"
#include "core/image/nine_slice.hpp"
#include "gui/app/sprite_images.hpp"
#include "gui/platform/gl_texture.hpp"
#include <imgui.h>
#include <imgui_internal.h>

namespace pixelpack::gui
{
    class SlicePreview
    {
    public:

        [[nodiscard]] bool IsSmooth() const noexcept;
        [[nodiscard]] bool Update(const Image &source, const NineSlice &slice, const bool isEditing);
        [[nodiscard]] const Image &GetPackedImage() const noexcept;
        void ToggleSmooth() noexcept;
        void Reset() noexcept;
        void Invalidate() noexcept;
        void Draw(const SpriteImage &image, const NineSlice &slice, const ImRect &area, const float maxZoom, const bool isCurrent);
        void DrawStats(const Image &source, const bool isCurrent) const;

    private:

        enum class Mode
        {
            packed,
            original,
            difference
        };

        struct Packed
        {
            int maxDifference {0};
            bool isSmooth {true};
            bool isValid {false};
            NineSlice slice {};
            Image image {};
            GlTexture texture {};
            GlTexture difference {};
        };

        void DrawBar(const ImRect &area);
        void Resize(const ImVec2 corner, const float zoom);

        int width {0};
        int height {0};
        int resizeWidth {0};
        int resizeHeight {0};
        float resizeZoom {1.0F};
        bool isResizing {false};
        bool isSmooth {true};
        Mode mode {Mode::packed};
        ImVec2 resizeMouse {};
        Packed packed {};
    };
}
