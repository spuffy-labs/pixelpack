#include "gui/panels/slice_preview.hpp"
#include "gui/panels/slice_widgets.hpp"
#include "gui/panels/toggle_buttons.hpp"
#include "gui/widgets/theme.hpp"
#include "gui/widgets/widgets.hpp"
#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kCornerSize {14.0F};
        constexpr auto kDimmedAlpha {0.3F};
        constexpr auto kMaxPreviewLength {2048};
        constexpr auto kLivePixels {1 << 20};
        constexpr auto kSubtleDifference {12};
        constexpr auto kHeatStep {20};
        constexpr auto kPercent {100.0};
        constexpr std::size_t kMaxPreviewPieces {20000};

        struct Spans
        {
            int w {0};
            int h {0};
            std::vector<SliceSpan> columns {};
            std::vector<SliceSpan> rows {};
        };

        [[nodiscard]] const char *DescribeDifference(const int difference) noexcept
        {
            return difference <= kInvisibleDifference
                ? "invisible"
                : difference <= kSubtleDifference ? "subtle" : "visible";
        }

        [[nodiscard]] ImU32 PickDifferenceColor(const int difference) noexcept
        {
            return difference <= kInvisibleDifference
                ? GetColors().blue
                : difference <= kSubtleDifference ? GetColors().overprint : GetColors().pinkInk;
        }

        [[nodiscard]] Image MakeHeatImage(const std::vector<std::uint8_t> &differences, const int w, const int h)
        {
            const auto color {GetColors().pink};
            Image heat {.w = w, .h = h, .pixels = std::vector<std::uint8_t>(differences.size() * kChannelCount)};

            for (std::size_t idx {0}; idx < differences.size(); ++idx)
            {
                auto *const pixel {heat.pixels.data() + idx * kChannelCount};
                const auto difference {static_cast<int>(differences[idx])};
                pixel[0] = static_cast<std::uint8_t>(color >> IM_COL32_R_SHIFT);
                pixel[1] = static_cast<std::uint8_t>(color >> IM_COL32_G_SHIFT);
                pixel[2] = static_cast<std::uint8_t>(color >> IM_COL32_B_SHIFT);
                pixel[kAlphaChannel] = static_cast<std::uint8_t>(std::min(255, difference * kHeatStep));
            }

            return heat;
        }

        [[nodiscard]] Spans MakeSpans(const int w, const int h, const NineSlice &slice, const int targetW, const int targetH)
        {
            const auto &borders {slice.borders};
            auto columns {MakeSliceSpans(w, borders.left, borders.right, targetW, slice.fillX)};
            auto rows {MakeSliceSpans(h, borders.top, borders.bottom, targetH, slice.fillY)};

            if (columns.size() * rows.size() > kMaxPreviewPieces)
            {
                columns = MakeSliceSpans(w, borders.left, borders.right, targetW, SliceFill::stretch);
                rows = MakeSliceSpans(h, borders.top, borders.bottom, targetH, SliceFill::stretch);
            }

            return {.w = w, .h = h, .columns = std::move(columns), .rows = std::move(rows)};
        }

        void DrawSlicedImage(ImDrawList *const drawList, const ImTextureID texture, const Spans &spans, const ImVec2 origin, const float zoom, const ImU32 tint, const bool isSmooth)
        {
            const auto textureW {static_cast<float>(spans.w)};
            const auto textureH {static_cast<float>(spans.h)};
            BeginFilteredSampling(drawList, isSmooth);

            for (const auto &row : spans.rows)
            {
                for (const auto &column : spans.columns)
                {
                    const auto min {ImVec2 {origin.x + static_cast<float>(column.from) * zoom, origin.y + static_cast<float>(row.from) * zoom}};
                    const auto max {ImVec2 {min.x + static_cast<float>(column.length) * zoom, min.y + static_cast<float>(row.length) * zoom}};
                    const auto uvMin {ImVec2 {static_cast<float>(column.sourceFrom) / textureW, static_cast<float>(row.sourceFrom) / textureH}};
                    const auto uvMax {ImVec2 {static_cast<float>(column.sourceFrom + column.sourceLength) / textureW, static_cast<float>(row.sourceFrom + row.sourceLength) / textureH}};
                    drawList->AddImage(ImTextureRef {texture}, min, max, uvMin, uvMax, tint);
                }
            }

            EndTextureSampling(drawList);
        }
    }

    bool SlicePreview::IsSmooth() const noexcept
    {
        return isSmooth;
    }

    bool SlicePreview::Update(const Image &source, const NineSlice &slice, const bool isEditing)
    {
        if (packed.isValid && packed.slice == slice && packed.isSmooth == isSmooth)
        {
            return true;
        }

        if (isEditing && source.w * source.h > kLivePixels)
        {
            return false;
        }

        packed.image = CompressNineSlice(source, slice);

        const auto differences {ComputeDifferences(source, ExpandNineSlice(packed.image, slice, source.w, source.h, isSmooth))};

        packed.maxDifference = differences.empty() ? 0 : *std::ranges::max_element(differences);
        packed.slice = slice;
        packed.isSmooth = isSmooth;
        packed.isValid = packed.texture.Upload(packed.image) && packed.difference.Upload(MakeHeatImage(differences, source.w, source.h));
        return packed.isValid;
    }

    const Image &SlicePreview::GetPackedImage() const noexcept
    {
        return packed.image;
    }

    void SlicePreview::ToggleSmooth() noexcept
    {
        isSmooth = !isSmooth;
    }

    void SlicePreview::Reset() noexcept
    {
        width = 0;
        height = 0;
    }

    void SlicePreview::Invalidate() noexcept
    {
        packed.isValid = false;
    }

    void SlicePreview::Draw(const SpriteImage &image, const NineSlice &slice, const ImRect &area, const float maxZoom, const bool isCurrent)
    {
        DrawBar(area);

        if (width == 0)
        {
            width = std::min(image.w * 2, kMaxPreviewLength);
            height = std::min(image.h * 2, kMaxPreviewLength);
        }

        const auto isPacked {mode == Mode::packed && isCurrent};
        const auto natural {MakeSpans(image.w, image.h, slice, width, height)};
        const auto isWaiting {mode != Mode::original && !isCurrent};
        const auto caption {std::format("Preview at {}\u00d7{} px{}", width, height, isWaiting ? "  \u00b7  updates when you release the mouse" : "")};
        const auto content {DrawCaption(ImRect {ImVec2 {area.Min.x, area.Min.y + ComputeToolbarHeight() + kCaptionGap}, area.Max}, caption)};
        const auto fitZoom {ComputeFitZoom(ImVec2 {content.GetWidth() - kCornerSize, content.GetHeight() - kCornerSize}, width, height, maxZoom)};
        const auto zoom {isResizing ? resizeZoom : fitZoom};
        const auto origin {ImVec2 {std::floor(content.Min.x + 1.0F), std::floor(content.Min.y + 1.0F)}};
        const auto max {ImVec2 {origin.x + static_cast<float>(width) * zoom, origin.y + static_cast<float>(height) * zoom}};
        const auto isDimmed {mode == Mode::difference};
        const auto tint {isDimmed ? ImGui::GetColorU32(IM_COL32_WHITE, kDimmedAlpha) : IM_COL32_WHITE};
        auto *const drawList {ImGui::GetWindowDrawList()};

        drawList->PushClipRect(content.Min, content.Max, true);
        DrawChecker(drawList, origin, max);

        const auto texture {isPacked ? static_cast<ImTextureID>(packed.texture.GetId()) : image.texture};
        const auto spans {isPacked ? MakeSpans(packed.image.w, packed.image.h, slice, width, height) : natural};
        DrawSlicedImage(drawList, texture, spans, origin, zoom, tint, isSmooth);

        if (isDimmed && isCurrent)
        {
            DrawSlicedImage(drawList, static_cast<ImTextureID>(packed.difference.GetId()), natural, origin, zoom, IM_COL32_WHITE, isSmooth);
        }

        DrawPaddingBox(drawList, origin, max, slice.padding, zoom);
        drawList->AddRect(ImVec2 {origin.x - 1.0F, origin.y - 1.0F}, ImVec2 {max.x + 1.0F, max.y + 1.0F}, ImGui::GetColorU32(GetColors().blue));
        drawList->PopClipRect();
        Resize(max, zoom);
    }

    void SlicePreview::DrawStats(const Image &source, const bool isCurrent) const
    {
        ImGui::PushFont(GetFonts().body, kSmallTextSize + 1.0F);

        if (!isCurrent)
        {
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(GetColors().mutedInk), "Measuring when you release the mouse\u2026");
            ImGui::PopFont();
            return;
        }

        const auto sourcePixels {static_cast<double>(source.w) * source.h};
        const auto packedPixels {static_cast<double>(packed.image.w) * packed.image.h};
        const auto saved {static_cast<int>(std::lround(kPercent * (1.0 - packedPixels / sourcePixels)))};
        const auto size {packedPixels == sourcePixels ? std::format("Stored whole: {}\u00d7{} px", source.w, source.h) : std::format("{}\u00d7{} px instead of {}\u00d7{}: {}% fewer pixels", packed.image.w, packed.image.h, source.w, source.h, saved)};
        const auto difference {std::format("Largest difference {}/255: {}", packed.maxDifference, DescribeDifference(packed.maxDifference))};

        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(GetColors().ink), "%s", size.c_str());
        ImGui::SetItemTooltip("In image pixels, before the global Scale and the sprite scale");
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(PickDifferenceColor(packed.maxDifference)), "%s", difference.c_str());
        ImGui::SetItemTooltip("How far the packed sprite, stretched back to its size, drifts from the image file at worst. Up to %d is invisible, up to %d subtle. Switch the preview to Difference to see where", kInvisibleDifference, kSubtleDifference);
        ImGui::PopFont();
    }

    void SlicePreview::DrawBar(const ImRect &area)
    {
        const auto barHeight {ComputeToolbarHeight()};
        const auto Segment = [this, barHeight](const char *const label, const Mode value, const char *const tooltip)
        {
            if (DrawSegmentButton(label, mode == value, barHeight))
            {
                mode = value;
            }

            ImGui::SetItemTooltip("%s", tooltip);
            ImGui::SameLine();
        };

        ImGui::SetCursorScreenPos(area.Min);
        BeginToolbar(barHeight);
        Segment("Packed", Mode::packed, "What the game draws from the atlas, with the middle as small as set below");
        Segment("Original", Mode::original, "The image file stretched the same way, to compare");
        Segment("Difference", Mode::difference, "Pink where the packed sprite differs from the original: the stronger the pink, the larger the difference");
        EndToolbar();
    }

    void SlicePreview::Resize(const ImVec2 corner, const float zoom)
    {
        const auto &io {ImGui::GetIO()};
        const auto half {kCornerSize / 2.0F};

        ImGui::SetCursorScreenPos(ImVec2 {corner.x - half, corner.y - half});
        ImGui::InvisibleButton("##previewCorner", ImVec2 {kCornerSize, kCornerSize});

        if (ImGui::IsItemActivated())
        {
            resizeZoom = zoom;
            resizeWidth = width;
            resizeHeight = height;
            resizeMouse = io.MousePos;
        }

        isResizing = ImGui::IsItemActive();

        if (isResizing)
        {
            width = std::clamp(resizeWidth + static_cast<int>(std::lround((io.MousePos.x - resizeMouse.x) / resizeZoom)), 1, kMaxPreviewLength);
            height = std::clamp(resizeHeight + static_cast<int>(std::lround((io.MousePos.y - resizeMouse.y) / resizeZoom)), 1, kMaxPreviewLength);
        }

        const auto isHot {isResizing || ImGui::IsItemHovered()};

        if (isHot)
        {
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNWSE);
        }

        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        {
            Reset();
        }

        ImGui::SetItemTooltip("Drag to resize the preview; double-click to reset it");
        ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), ImGui::GetColorU32(isHot ? GetColors().overprint : GetColors().pink), 2.0F);
    }
}
