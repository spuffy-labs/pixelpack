#include "gui/panels/sprite_settings_panel.hpp"
#include "gui/panels/slice_panel.hpp"
#include "core/utf8.hpp"
#include "gui/shell/panes.hpp"
#include "gui/widgets/theme.hpp"
#include "gui/widgets/widgets.hpp"
#include <cmath>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kScaleStep {0.05};
        constexpr auto kPanePadding {ImVec2 {14.0F, 12.0F}};
        constexpr auto kTitleButtonGap {8.0F};
        constexpr auto kHeaderBottomGap {6.0F};
        constexpr auto kMaxInset {16384};

        struct ScalePreset
        {
            double value {1.0};
            const char *label {""};
        };

        constexpr std::array kScalePresets
        {
            ScalePreset {.value = 1.0, .label = "\u00d71.00"},
            ScalePreset {.value = 0.75, .label = "\u00d70.75"},
            ScalePreset {.value = 0.5, .label = "\u00d70.5"},
            ScalePreset {.value = 0.25, .label = "\u00d70.25"}
        };

        struct InsetLimits
        {
            int w {kMaxInset};
            int h {kMaxInset};
        };

        [[nodiscard]] double FindEffectiveScale(const SpriteScales &scales, const std::filesystem::path &path)
        {
            const auto rule {FindSpriteRule(scales, path)};
            return rule == scales.end() ? 1.0 : rule->second;
        }

        [[nodiscard]] bool DrawTitleBar(const std::string &title, Selection &selection)
        {
            const auto top {ImGui::GetCursorScreenPos()};
            const auto width {ImGui::GetContentRegionAvail().x};
            const auto titleEnd {top.x + width - ImGui::GetFrameHeight() - kTitleButtonGap};

            ImGui::PushFont(GetFonts().heavy, kSectionSize);
            ImGui::PushStyleColor(ImGuiCol_Text, GetColors().pinkInk);
            ImGui::Dummy(ImVec2 {titleEnd - top.x, ImGui::GetTextLineHeight()});
            ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), top, ImVec2 {titleEnd, ImGui::GetItemRectMax().y}, titleEnd, title.c_str(), nullptr, nullptr);

            const auto isClipped {ImGui::CalcTextSize(title.c_str()).x > titleEnd - top.x};
            ImGui::PopStyleColor();
            ImGui::PopFont();

            if (isClipped)
            {
                ImGui::SetItemTooltip("%s", title.c_str());
            }

            const auto afterTitle {ImGui::GetCursorScreenPos()};
            ImGui::SetCursorScreenPos(ImVec2 {top.x + width - ImGui::GetFrameHeight(), top.y + 2.0F});

            if (DrawCrossButton("##clearSelection", ImGui::GetFrameHeight()))
            {
                selection.Clear();
                return true;
            }

            ImGui::SetItemTooltip("Clear the selection (Esc)");
            ImGui::SetCursorScreenPos(afterTitle);
            return false;
        }

        [[nodiscard]] bool DrawInsetFields(const char *const id, Insets &insets, std::array<std::string, 4> &texts, const InsetLimits &limits, const char *const tooltip)
        {
            auto isChanged {false};
            ImGui::PushID(id);
            BeginField("Left");
            isChanged |= DrawIntStepper("##left", insets.left, texts[0], 0, std::max(0, limits.w - insets.right));
            ImGui::SetItemTooltip("%s", tooltip);
            BeginField("Top");
            isChanged |= DrawIntStepper("##top", insets.top, texts[1], 0, std::max(0, limits.h - insets.bottom));
            ImGui::SetItemTooltip("%s", tooltip);
            BeginField("Right");
            isChanged |= DrawIntStepper("##right", insets.right, texts[2], 0, std::max(0, limits.w - insets.left));
            ImGui::SetItemTooltip("%s", tooltip);
            BeginField("Bottom");
            isChanged |= DrawIntStepper("##bottom", insets.bottom, texts[3], 0, std::max(0, limits.h - insets.top));
            ImGui::SetItemTooltip("%s", tooltip);
            ImGui::PopID();
            return isChanged;
        }

        [[nodiscard]] bool DrawMiddleField(const char *const label, const char *const id, int &value, std::string &text, const SliceFill fill)
        {
            const auto isTiled {fill != SliceFill::stretch};
            BeginField(label);
            ImGui::BeginDisabled(isTiled);

            const auto isChanged {DrawOptionalIntInput(id, value, text, kMaxInset, "whole")};
            ImGui::EndDisabled();
            ImGui::SetItemTooltip(isTiled ? "A tile fill repeats the middle as it is, so it is stored whole" : "Pixels of the stretched middle kept in the atlas, in image pixels; empty keeps it whole. Tune it with the preview in the middle of the 9-slice view");
            return isChanged && !isTiled;
        }

        [[nodiscard]] ImDrawFlags ComputePresetCorners(const std::size_t idx) noexcept
        {
            return idx == 0
                ? ImDrawFlags_RoundCornersLeft
                : idx + 1 == kScalePresets.size() ? ImDrawFlags_RoundCornersRight : ImDrawFlags_RoundCornersNone;
        }

        [[nodiscard]] ImU32 ComputePresetTextColor(const bool isOn, const bool isHovered) noexcept
        {
            return isOn
                ? GetColors().pinkInk
                : isHovered ? GetColors().overprint : GetColors().ink;
        }

        [[nodiscard]] const char *DescribeOwnScale(const bool isSingle, const std::filesystem::path &first)
        {
            return !isSingle
                ? "Set on the selected items."
                : std::filesystem::is_directory(first) ? "Set on this folder. Sprites inside with their own scale keep it." : "Set on this sprite.";
        }

        [[nodiscard]] InsetLimits FindInsetLimits(const Document &doc, const std::span<const std::filesystem::path> paths, SpriteImages &images)
        {
            if (paths.size() != 1 || !std::ranges::contains(doc.GetSpritePaths(), paths.front()))
            {
                return {};
            }

            const auto image {images.Request(paths.front())};
            return image.isLoaded ? InsetLimits {.w = image.w, .h = image.h} : InsetLimits {};
        }

        [[nodiscard]] std::string FormatSlice(const std::optional<NineSlice> &slice)
        {
            if (!slice)
            {
                return "Off";
            }

            const auto &borders {slice->borders};
            return std::format("{}, {}, {}, {}", borders.left, borders.top, borders.right, borders.bottom);
        }

        [[nodiscard]] std::string DescribeSliceOrigin(const SpriteSlices &slices, const std::span<const std::filesystem::path> paths, const bool isMixed)
        {
            const auto &first {paths.front()};
            const auto HasOwnSlice = [&slices](const auto &path)
            {
                return slices.contains(MakeSpriteKey(path));
            };

            if (isMixed)
            {
                return "The selected items have different 9-slices. A change gives them all these values.";
            }

            if (std::ranges::any_of(paths, HasOwnSlice))
            {
                if (paths.size() != 1)
                {
                    return "Set on the selected items. Values are image pixels, before scaling.";
                }

                return std::filesystem::is_directory(first) ? "Set on this folder. Sprites inside with their own 9-slice keep it." : "Set on this sprite. Values are image pixels, before scaling.";
            }

            const auto rule {FindSpriteRule(slices, first)};
            return rule == slices.end() ? std::string {} : std::format("Inherited from the folder {}.", ConvertToUtf8(rule->first.filename()));
        }

        [[nodiscard]] std::string FormatAtlasSize(const Document &doc, const std::filesystem::path &path, const SpriteImage &image)
        {
            if (!image.isLoaded)
            {
                return "\u2026";
            }

            const auto size {ComputePackedSize(doc.GetSettings(), path, image.w, image.h)};
            return std::format("{}\u00d7{}", size.w, size.h);
        }

        [[nodiscard]] std::optional<std::filesystem::path> FindFirstSprite(const Document &doc, const std::span<const std::filesystem::path> paths)
        {
            const auto IsCovered = [paths](const auto &sprite)
            {
                return std::ranges::any_of(paths, [&sprite](const auto &path)
                {
                    return sprite == path || IsWithin(sprite, path);
                });
            };
        
            const auto &sprites {doc.GetSpritePaths()};
            const auto found {std::ranges::find_if(sprites, IsCovered)};
            return found == sprites.end() ? std::nullopt : std::optional {*found};
        }

        void DrawValueField(const char *const label, const std::string &text, const char *const tooltip)
        {
            BeginField(label);
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(text.c_str());
            ImGui::SetItemTooltip("%s", tooltip);
        }

        void DrawSpriteSizes(const Document &doc, const std::filesystem::path &path, SpriteImages &images)
        {
            const auto image {images.Request(path)};
            const auto &settings {doc.GetSettings()};
            DrawValueField("Image size", image.isLoaded ? std::format("{}\u00d7{}", image.w, image.h) : std::string {"\u2026"}, "Size of the image file");
            DrawValueField("In the atlas", FormatAtlasSize(doc, path, image), "Size of the sprite in the atlas: the image size times the global Scale and the sprite scale. A 9-slice with a smaller middle takes less");
            DrawValueField("9-slice", FormatSlice(FindNineSlice(settings.spriteSlices, path)), "Borders that never stretch: left, top, right and bottom. Edit them in the 9-slice view (Ctrl+3)");
        }

        void DrawScalePresets(Document &doc, const std::span<const std::filesystem::path> paths, const double value, const bool isMixed)
        {
            const auto height {ImGui::GetFrameHeight()};
            const auto barMin {ImGui::GetCursorScreenPos()};
            const auto barW {ImGui::GetContentRegionAvail().x};
            const auto segmentW {barW / static_cast<float>(kScalePresets.size())};
            auto *const drawList {ImGui::GetWindowDrawList()};

            ImGui::PushFont(GetFonts().strong, kTextSize);

            for (std::size_t idx {0}; idx < kScalePresets.size(); ++idx)
            {
                const auto [preset, label] {kScalePresets[idx]};
                const auto isOn {!isMixed && value == preset};
                const auto min {ImVec2 {std::floor(barMin.x + segmentW * static_cast<float>(idx)), barMin.y}};
                const auto max {ImVec2 {std::floor(barMin.x + segmentW * static_cast<float>(idx + 1)), barMin.y + height}};

                ImGui::SetCursorScreenPos(min);
                ImGui::PushID(static_cast<int>(idx));

                if (ImGui::InvisibleButton("##preset", ImVec2 {max.x - min.x, height}))
                {
                    doc.SetSpriteScale(paths, preset);
                }

                ImGui::PopID();

                const auto isHovered {ImGui::IsItemHovered()};
                const auto textSize {ImGui::CalcTextSize(label)};

                if (isOn || isHovered)
                {
                    drawList->AddRectFilled(min, max, ImGui::GetColorU32(isOn ? GetColors().pinkTint : GetColors().overprintTint), 3.0F, ComputePresetCorners(idx));
                }

                if (idx > 0)
                {
                    drawList->AddLine(ImVec2 {min.x, min.y}, ImVec2 {min.x, max.y}, ImGui::GetColorU32(GetColors().blue));
                }

                drawList->AddText(ImVec2 {std::floor((min.x + max.x - textSize.x) / 2.0F), std::floor((min.y + max.y - textSize.y) / 2.0F)}, ImGui::GetColorU32(ComputePresetTextColor(isOn, isHovered)), label);
            }

            ImGui::PopFont();
            drawList->AddRect(barMin, ImVec2 {barMin.x + barW, barMin.y + height}, ImGui::GetColorU32(GetColors().blue), 3.0F);
            ImGui::SetCursorScreenPos(ImVec2 {barMin.x, barMin.y + height});
        }
    }

    void SpriteSettingsPanel::Draw(const ImRect &rect, Document &doc, Selection &selection, SpriteImages &images, const View view)
    {
        if (BeginPane("##spriteSettings", rect, kPanePadding))
        {
            if (selection.IsEmpty())
            {
                DrawHeading("Sprite settings", GetFonts().heavy, kSectionSize, GetColors().blue);
                DrawNote("Select sprites or folders in the list on the left to change their settings.");
            }
            else if (DrawHeader(doc, selection, images))
            {
                view == View::slices ? DrawSliceSections(doc, selection.GetPaths(), images) : DrawSpriteSections(doc, selection.GetPaths());
            }
        }

        EndPane();
    }

    bool SpriteSettingsPanel::DrawHeader(const Document &doc, Selection &selection, SpriteImages &images)
    {
        const auto paths {selection.GetPaths()};
        const auto &first {paths.front()};
        const auto isSingle {paths.size() == 1};
        const auto title {isSingle ? ConvertToUtf8(first.filename()) : std::format("{} selected", paths.size())};

        if (DrawTitleBar(title, selection))
        {
            return false;
        }

        const auto &spritePaths {doc.GetSpritePaths()};
        const auto isSprite {isSingle && std::ranges::contains(spritePaths, first)};

        if (isSprite)
        {
            DrawNote(ConvertToUtf8(first.parent_path().filename()));
        }

        ImGui::Dummy(ImVec2 {0.0F, kHeaderBottomGap});

        if (isSprite)
        {
            DrawSpriteSizes(doc, first, images);
            return true;
        }

        const auto IsCovered = [&selection](const auto &path)
        {
            return selection.Covers(path);
        };

        const auto covered {std::ranges::count_if(spritePaths, IsCovered)};

        DrawValueField("Sprites", std::to_string(covered), "Sprites in the selection, folders included");
        return true;
    }

    void SpriteSettingsPanel::DrawSpriteSections(Document &doc, const std::span<const std::filesystem::path> paths)
    {
        if (BeginSection("Packing", true))
        {
            DrawDisabled(doc, paths);
        }

        EndSection();

        if (BeginSection("Scale", true))
        {
            DrawScale(doc, paths);
        }

        EndSection();
    }

    void SpriteSettingsPanel::DrawSliceSections(Document &doc, const std::span<const std::filesystem::path> paths, SpriteImages &images)
    {
        if (BeginSection("9-slice", true))
        {
            DrawSlice(doc, paths, images);
        }

        EndSection();

        if (BeginSection("Content padding", false))
        {
            DrawSlicePadding(doc, paths, images);
        }

        EndSection();
    }

    void SpriteSettingsPanel::DrawDisabled(Document &doc, const std::span<const std::filesystem::path> paths)
    {
        const auto &settings {doc.GetSettings()};
        const auto IsDisabled = [&settings](const auto &path)
        {
            return IsSpriteDisabled(settings.disabledSprites, path);
        };

        auto isOn {std::ranges::all_of(paths, IsDisabled)};
        const auto isMixed {!isOn && std::ranges::any_of(paths, IsDisabled)};

        if (DrawInkCheckbox("Disabled", isOn))
        {
            doc.SetSpriteDisabled(paths, isOn);
            return;
        }

        ImGui::SetItemTooltip("Leaves the sprite out of the atlas without deleting the file (Ctrl+D). Disabled sprites in the global settings chooses a magenta placeholder or no frame at all");

        if (isMixed)
        {
            return DrawNote("Some of the selected items are disabled.");
        }

        if (isOn)
        {
            DrawNote(settings.disabledMode == DisabledMode::placeholder ? "Not packed: the data keeps its frame and size, drawn from a magenta pixel." : "Not packed and left out of the data file.");
        }
    }

    void SpriteSettingsPanel::DrawScale(Document &doc, const std::span<const std::filesystem::path> paths)
    {
        const auto &scales {doc.GetSettings().spriteScales};
        const auto &first {paths.front()};
        const auto firstRule {FindSpriteRule(scales, first)};
        const auto HasDifferentScale = [&scales, &first](const auto &path)
        {
            return FindEffectiveScale(scales, path) != FindEffectiveScale(scales, first);
        };

        const auto HasOwnScale = [&scales](const auto &path)
        {
            return scales.contains(MakeSpriteKey(path));
        };

        const auto isMixed {std::ranges::any_of(paths, HasDifferentScale)};
        const auto hasOwn {std::ranges::any_of(paths, HasOwnScale)};
        auto value {FindEffectiveScale(scales, first)};

        BeginField("Factor");

        if (DrawScaleInput("##spriteScale", value, scaleText, isMixed, kMinSpriteScale, kMaxSpriteScale, kScaleStep))
        {
            doc.SetSpriteScale(paths, value);
        }

        ImGui::SetItemTooltip("Scale in the atlas, from 0.01 to 1. It multiplies the global Scale, and the JSON frame gets a \"scale\" field so the game can draw the sprite at its original size");
        ImGui::Dummy(ImVec2 {0.0F, 2.0F});
        DrawScalePresets(doc, paths, value, isMixed);
        ImGui::Dummy(ImVec2 {0.0F, 2.0F});

        if (hasOwn)
        {
            return DrawNote(DescribeOwnScale(paths.size() == 1, first));
        }

        if (firstRule != scales.end() && !isMixed)
        {
            return DrawNote(std::format("Inherited from the folder {}.", ConvertToUtf8(firstRule->first.filename())));
        }

        DrawNote(isMixed ? "The selected items have different scales." : "Packed at full size.");
    }

    void SpriteSettingsPanel::DrawSlice(Document &doc, const std::span<const std::filesystem::path> paths, SpriteImages &images)
    {
        const auto &slices {doc.GetSettings().spriteSlices};
        const auto current {FindNineSlice(slices, paths.front())};
        const auto HasDifferentSlice = [&slices, &current](const auto &path)
        {
            return FindNineSlice(slices, path) != current;
        };

        const auto isMixed {std::ranges::any_of(paths, HasDifferentSlice)};
        auto isOn {current.has_value()};

        if (DrawInkCheckbox("Use 9-slice", isOn))
        {
            const auto sprite {FindFirstSprite(doc, paths)};

            doc.SetSpriteSlice(paths, isOn ? std::optional {sprite ? MakeSliceFromFile(*sprite) : NineSlice {}} : std::nullopt);
            return;
        }

        ImGui::SetItemTooltip("Keeps the borders sharp when the game resizes the sprite, for buttons, panels and frames. The JSON frame gets a \"nineSlice\" object and the sprite is never trimmed");

        if (const auto format {doc.GetSettings().dataFormat}; isOn && !GetFormatSupport(format).canSlice)
        {
            DrawNote(std::format("{} has no 9-slices: this is kept for the other formats, and the sprite is packed like any other.", GetDataFormatLabel(format)));
        }

        if (!current)
        {
            DrawNote(isMixed ? "The selected items have different 9-slices." : "Turn it on for sprites the game draws at many sizes: the corners stay sharp while the middle stretches or repeats.");
            return;
        }

        auto slice {*current};
        auto isChanged {DrawInsetFields("borders", slice.borders, borderTexts, FindInsetLimits(doc, paths, images), "Pixels of the image edge that never stretch")};

        ImGui::Dummy(ImVec2 {0.0F, 2.0F});

        if (DrawTextButton("Detect the borders"))
        {
            const auto sprite {FindFirstSprite(doc, paths)};
            const auto image {sprite ? ReadImage(*sprite) : std::unexpected(std::string {"no sprite selected"})};
            const auto detected {image ? DetectNineSlice(*image) : std::nullopt};

            if (detected)
            {
                slice.borders = *detected;
                isChanged = true;
            }
            else
            {
                doc.SetStatus("No repeating rows or columns found: set the borders by hand", true);
            }
        }

        ImGui::SetItemTooltip("Finds the longest run of rows and columns that look the same, inside the image, and makes it the middle");
        const auto isTileLimited {(slice.fillX != SliceFill::stretch || slice.fillY != SliceFill::stretch) && !GetFormatSupport(doc.GetSettings().dataFormat).canTileSlices};

        BeginMuted(isTileLimited);
        isChanged |= DrawOptionCombo("Horizontal fill", "##fillX", kSliceFills, slice.fillX, "How the middle columns fill a wider size");
        isChanged |= DrawOptionCombo("Vertical fill", "##fillY", kSliceFills, slice.fillY, "How the middle rows fill a taller size");
        EndMuted();

        if (isTileLimited)
        {
            DrawNote(std::format("{} always stretches the middle: the tile fill is kept for JSON and Godot.", GetDataFormatLabel(doc.GetSettings().dataFormat)));
        }

        isChanged |= DrawMiddleField("Middle width", "##middleW", slice.middleW, middleTexts[0], slice.fillX);
        isChanged |= DrawMiddleField("Middle height", "##middleH", slice.middleH, middleTexts[1], slice.fillY);

        if (isChanged)
        {
            doc.SetSpriteSlice(paths, slice);
        }

        ImGui::Dummy(ImVec2 {0.0F, 2.0F});

        if (const auto origin {DescribeSliceOrigin(slices, paths, isMixed)}; !origin.empty())
        {
            DrawNote(origin);
        }
    }

    void SpriteSettingsPanel::DrawSlicePadding(Document &doc, const std::span<const std::filesystem::path> paths, SpriteImages &images)
    {
        const auto current {FindNineSlice(doc.GetSettings().spriteSlices, paths.front())};

        if (!current)
        {
            DrawNote("Turn on the 9-slice first.");
            return;
        }

        auto slice {*current};

        if (DrawInsetFields("padding", slice.padding, paddingTexts, FindInsetLimits(doc, paths, images), "Distance of the content, such as a label, from the edge of the sprite"))
        {
            doc.SetSpriteSlice(paths, slice);
        }

        DrawNote("Where text and icons go inside the sprite, drawn in violet. Written as nineSlice.padding in JSON, pad in Spine and the content margins in Godot.");
    }
}
