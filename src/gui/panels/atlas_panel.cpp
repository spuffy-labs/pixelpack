#include "gui/panels/atlas_panel.hpp"
#include "gui/panels/sprite_outlines.hpp"
#include "gui/panels/toggle_buttons.hpp"
#include "gui/shell/panes.hpp"
#include "gui/widgets/theme.hpp"
#include "gui/widgets/widgets.hpp"
#include <cmath>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kMaxZoom {8.0F};
        constexpr auto kZoomStep {1.25F};
        constexpr auto kWheelZoomStep {1.1F};
        constexpr auto kZoomPresetTolerance {0.001F};
        constexpr auto kZoomComboWidth {98.0F};
        constexpr auto kControlExtraHeight {4.0F};
        constexpr auto kControlPaddingX {10.0F};
        constexpr auto kControlsBottomGap {6.0F};
        constexpr auto kHeaderGap {6.0F};
        constexpr auto kPanePadding {ImVec2 {16.0F, 16.0F}};
        constexpr std::array kZoomPresets {0.1F, 0.25F, 0.5F, 1.0F, 2.0F, 4.0F, 8.0F};

        void DrawSheetHeader(ImDrawList *const drawList, const Image &image, const std::size_t idx, const std::size_t count, const ImVec2 slot, const ImVec2 size, const float headerBottom)
        {
            const auto title {std::format("Sheet {} / {}", idx + 1, count)};
            const auto dimensions {std::format("{}\u00d7{}", image.w, image.h)};
            const auto textPos {ImVec2 {slot.x + kHeaderGap, slot.y + kHeaderGap - 1.0F}};

            drawList->AddRectFilled(slot, ImVec2 {slot.x + size.x, headerBottom}, ImGui::GetColorU32(GetColors().blueTint));
            ImGui::PushFont(GetFonts().heavy, kSheetTitleSize);
            drawList->AddText(textPos, ImGui::GetColorU32(GetColors().blue), title.c_str());

            const auto titleW {ImGui::CalcTextSize(title.c_str()).x};
            ImGui::PopFont();
            ImGui::PushFont(GetFonts().body, kSmallTextSize + 1.0F);
            const auto dimensionsW {ImGui::CalcTextSize(dimensions.c_str()).x};

            if (titleW + dimensionsW + 3.0F * kHeaderGap < size.x)
            {
                drawList->AddText(ImVec2 {slot.x + size.x - dimensionsW - kHeaderGap, textPos.y + kSheetTitleSize - ImGui::GetFontSize() - 1.0F}, ImGui::GetColorU32(GetColors().ink), dimensions.c_str());
            }

            ImGui::PopFont();
        }
    }

    const std::optional<std::filesystem::path> &AtlasPanel::GetHoveredPath() const noexcept
    {
        return hoveredPath;
    }

    Command AtlasPanel::Draw(const ImRect &rect, const Document &doc, Selection &selection)
    {
        auto command {Command::none};
        hoveredPath.reset();

        if (BeginPane("##atlas", rect, kPanePadding, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
        {
            const auto &built {doc.GetBuilt()};

            if (!built)
            {
                doc.IsBusy() ? DrawEmptyState("Packing\u2026", "The sheets appear here as soon as the sprites are packed.") : DrawEmptyState("Drop folders here", "Or use Add folder. Every image inside, subfolders included, is packed into the sheets shown here.");
            }
            else if (!hasPreview)
            {
                DrawEmptyState("Too large to preview", "The atlas is bigger than this GPU can display. Export still works.");
            }
            else
            {
                DrawControls();
                command = DrawCanvas(*built, selection);
            }
        }

        EndPane();
        return command;
    }

    void AtlasPanel::Sync(const Document &doc)
    {
        if (revision == doc.GetRevision())
        {
            return;
        }

        const auto &built {doc.GetBuilt()};
        const auto count {built ? built->images.size() : std::size_t {0}};

        revision = doc.GetRevision();
        hasPreview = static_cast<bool>(built);

        if (previews.size() != count)
        {
            previews.clear();
            previews.resize(count);
        }

        for (std::size_t idx {0}; idx < count; ++idx)
        {
            hasPreview = previews[idx].Upload(built->images[idx]) && hasPreview;
        }
    }

    Command AtlasPanel::DrawCanvas(const BuiltAtlas &built, Selection &selection)
    {
        const auto &io {ImGui::GetIO()};

        ImGui::BeginChild("Canvas", ImVec2 {0.0F, 0.0F}, ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar | (io.KeyAlt ? ImGuiWindowFlags_NoScrollWithMouse : ImGuiWindowFlags_None));

        const auto headerH {kSheetTitleSize + 2.0F * kHeaderGap};
        const auto isCanvasHovered {ImGui::IsWindowHovered()};
        const auto isOverSheets {isCanvasHovered && ImGui::GetCurrentWindow()->InnerRect.Contains(io.MousePos)};

        if (isCanvasHovered && io.KeyAlt && io.MouseWheel != 0.0F)
        {
            ZoomAtMouse(io);
        }

        UpdatePanning(io, isOverSheets);

        const auto available {ImGui::GetContentRegionAvail()};

        if (isAutoZoom)
        {
            zoom = ComputeFitZoom(built, ImVec2 {available.x - 2.0F, available.y - 2.0F}, headerH);
        }

        const auto flow {LayOutSheets(built, zoom, available.x - 2.0F, headerH)};
        const auto inset {std::max(0.0F, std::floor((available.x - 2.0F - flow.w) / 2.0F))};
        const auto base {ImVec2 {ImGui::GetCursorScreenPos().x + 1.0F + inset, ImGui::GetCursorScreenPos().y + 1.0F}};
        const auto hovered {DrawSheets(built, flow, base, headerH)};
        auto command {Command::none};

        const auto isPlaceholder {hovered && built.sprites[hovered->idx].isPlaceholder};

        if (hovered && !isPlaceholder)
        {
            hoveredPath = built.sprites[hovered->idx].path;
        }

        if (hovered && !isPlaceholder && !isPanMode && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        {
            selection.SelectOnly(built.sprites[hovered->idx].path, Reveal::tree);
            command = Command::showSprites;
        }

        if (hovered && !isPanning)
        {
            DrawSpriteTag(built, hovered->idx, zoom, hovered->origin);
        }

        ImGui::SetCursorScreenPos(ImVec2 {base.x, base.y + flow.h});
        ImGui::Dummy(ImVec2 {flow.w, 1.0F});
        ImGui::EndChild();
        return command;
    }

    std::optional<AtlasPanel::HoveredSprite> AtlasPanel::DrawSheets(const BuiltAtlas &built, const SheetFlow &flow, const ImVec2 base, const float headerH)
    {
        auto *const drawList {ImGui::GetWindowDrawList()};
        std::optional<HoveredSprite> hovered {};

        for (std::size_t idx {0}; idx < built.images.size(); ++idx)
        {
            const auto &image {built.images[idx]};
            const auto slot {ImVec2 {base.x + flow.positions[idx].x, base.y + flow.positions[idx].y}};
            const auto origin {ImVec2 {slot.x, slot.y + headerH}};
            const auto size {ImVec2 {static_cast<float>(image.w) * zoom, static_cast<float>(image.h) * zoom}};

            DrawSheetHeader(drawList, image, idx, built.images.size(), slot, size, origin.y);
            ImGui::SetCursorScreenPos(origin);
            DrawChecker(drawList, origin, ImVec2 {origin.x + size.x, origin.y + size.y});
            BeginTextureSampling(drawList);
            ImGui::Image(ImTextureRef {static_cast<ImTextureID>(previews[idx].GetId())}, size);
            EndTextureSampling(drawList);

            const auto isImageHovered {ImGui::IsItemHovered()};

            drawList->AddRect(ImVec2 {slot.x - 1.0F, slot.y - 1.0F}, ImVec2 {origin.x + size.x + 1.0F, origin.y + size.y + 1.0F}, ImGui::GetColorU32(GetColors().blue));
            drawList->AddLine(ImVec2 {slot.x, origin.y - 1.0F}, ImVec2 {origin.x + size.x, origin.y - 1.0F}, ImGui::GetColorU32(GetColors().blue));

            if (shouldShowOutlines)
            {
                DrawOutlines(built, idx, zoom, drawList, origin);
            }

            if (!isImageHovered)
            {
                continue;
            }

            const auto mouse {ImGui::GetMousePos()};
            const auto spriteIdx {FindSpriteAt(built, idx, ImVec2 {(mouse.x - origin.x) / zoom, (mouse.y - origin.y) / zoom}, zoom)};

            hovered = spriteIdx ? std::optional {HoveredSprite {.idx = *spriteIdx, .origin = origin}} : std::nullopt;
        }

        return hovered;
    }

    void AtlasPanel::ZoomBy(const float factor)
    {
        SetZoom(zoom * factor);
    }

    void AtlasPanel::SetZoom(const float value)
    {
        zoom = std::clamp(value, kMinAtlasZoom, kMaxZoom);
        isAutoZoom = false;
    }

    void AtlasPanel::DrawControls()
    {
        const auto height {ImGui::GetFrameHeight() + kControlExtraHeight};
        const auto square {ImVec2 {height, height}};

        ImGui::PushFont(GetFonts().strong, kTextSize);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2 {-1.0F, 0.0F});
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2 {kControlPaddingX, (height - ImGui::GetFontSize()) / 2.0F});
        DrawZoomCombo();
        ImGui::SetItemTooltip("Zoom (Alt + mouse wheel)");
        ImGui::SameLine();

        if (DrawStepButton("##zoomOut", false, square))
        {
            ZoomBy(1.0F / kZoomStep);
        }

        ImGui::SetItemTooltip("Zoom out");
        ImGui::SameLine();

        if (DrawStepButton("##zoomIn", true, square))
        {
            ZoomBy(kZoomStep);
        }

        ImGui::SetItemTooltip("Zoom in");
        ImGui::SameLine();

        if (ImGui::Button("1:1", ImVec2 {0.0F, height}))
        {
            SetZoom(1.0F);
        }

        ImGui::SetItemTooltip("Actual size");
        ImGui::SameLine();

        if (DrawSegmentButton("Fit", isAutoZoom, height))
        {
            isAutoZoom = !isAutoZoom;
        }

        ImGui::SetItemTooltip("Keep all the sheets visible");
        ImGui::SameLine();

        if (DrawSegmentButton("Outlines", shouldShowOutlines, height))
        {
            shouldShowOutlines = !shouldShowOutlines;
        }

        ImGui::SetItemTooltip("Show the outline of every sprite");
        ImGui::SameLine();
        DrawHandToggle("##pan", isPanMode, square);
        ImGui::SetItemTooltip("Pan: drag the sheets with the left button (the middle button always pans)");
        ImGui::PopFont();
        ImGui::PopStyleVar(2);
        ImGui::Dummy(ImVec2 {0.0F, kControlsBottomGap});
    }

    void AtlasPanel::DrawZoomCombo()
    {
        const auto zoomText {std::format("{:.2f}\u00d7", zoom)};

        ImGui::SetNextItemWidth(kZoomComboWidth);

        if (!BeginInkCombo("##zoom", zoomText.c_str()))
        {
            return;
        }

        for (const auto preset : kZoomPresets)
        {
            if (DrawComboItem(std::format("{:g}\u00d7", preset).c_str(), std::abs(preset - zoom) < kZoomPresetTolerance))
            {
                SetZoom(preset);
            }
        }

        EndInkCombo();
    }

    void AtlasPanel::ZoomAtMouse(const ImGuiIO &io)
    {
        const auto previous {zoom};
        const auto local {ImVec2 {io.MousePos.x - ImGui::GetWindowPos().x, io.MousePos.y - ImGui::GetWindowPos().y}};
        ZoomBy(io.MouseWheel > 0.0F ? kWheelZoomStep : 1.0F / kWheelZoomStep);

        const auto ratio {zoom / previous};
        ImGui::SetScrollX((ImGui::GetScrollX() + local.x) * ratio - local.x);
        ImGui::SetScrollY((ImGui::GetScrollY() + local.y) * ratio - local.y);
    }

    void AtlasPanel::UpdatePanning(const ImGuiIO &io, const bool isOverSheets)
    {
        const auto isPanClicked {ImGui::IsMouseClicked(ImGuiMouseButton_Middle) || (isPanMode && ImGui::IsMouseClicked(ImGuiMouseButton_Left))};

        if (isOverSheets && isPanClicked)
        {
            isPanning = true;
        }

        if (isPanning && !ImGui::IsMouseDown(ImGuiMouseButton_Left) && !ImGui::IsMouseDown(ImGuiMouseButton_Middle))
        {
            isPanning = false;
        }

        if (isPanning)
        {
            ImGui::SetScrollX(ImGui::GetScrollX() - io.MouseDelta.x);
            ImGui::SetScrollY(ImGui::GetScrollY() - io.MouseDelta.y);
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
        }
        else if (isPanMode && isOverSheets)
        {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        }
    }
}
