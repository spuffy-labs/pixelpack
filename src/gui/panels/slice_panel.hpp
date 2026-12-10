#pragma once

#include "core/image/image.hpp"
#include "core/image/nine_slice.hpp"
#include "gui/app/document.hpp"
#include "gui/app/selection.hpp"
#include "gui/app/sprite_images.hpp"
#include "gui/panels/copy_finder.hpp"
#include "gui/panels/slice_preview.hpp"
#include <imgui.h>
#include <imgui_internal.h>
#include <cstddef>
#include <filesystem>
#include <future>
#include <optional>

namespace pixelpack::gui
{
    class SlicePanel
    {
    public:

        void Draw(const ImRect &rect, Document &doc, const Selection &selection, SpriteImages &images);
        void CommitDraft(Document &doc);

    private:

        struct Target
        {
            bool isCurrent {false};
            const std::filesystem::path &path;
            const SpriteImage &image;
            std::optional<NineSlice> slice {};
            std::optional<NineSlice> stored {};
        };

        [[nodiscard]] bool DrawMiddleControls(Document &doc, NineSlice &slice, const ImRect &area, const bool isCurrent);
        void DrawSprite(Document &doc, const std::filesystem::path &path, const SpriteImage &image);
        void DrawSpriteArea(Document &doc, const Target &target, const ImRect &area);
        void DrawSliceEditor(Document &doc, const Target &target, const ImRect &area);
        void LoadSource(const Document &doc, const std::filesystem::path &path);
        void DrawCopies(Document &doc, const NineSlice &slice);
        void DrawMiddleActions(NineSlice &slice);

        std::size_t sourceRevision {0};
        std::optional<NineSlice> draft {};
        std::optional<Image> source {};
        std::filesystem::path sourcePath {};
        std::filesystem::path shown {};
        CopyFinder copyFinder {};
        SlicePreview preview {};
        std::future<NineSlice> fitJob {};
        std::filesystem::path fitPath {};
    };

    [[nodiscard]] NineSlice MakeSliceFromFile(const std::filesystem::path &path);
}
