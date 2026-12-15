#include "gui/panels/settings_panel.hpp"
#include "gui/shell/panes.hpp"
#include "gui/widgets/widgets.hpp"
#include <cfloat>
#include <cmath>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kPanePadding {ImVec2 {14.0F, 12.0F}};
        constexpr std::array kMaxSizes {16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 8192, 16384};
        constexpr auto kMaxWidthLabel {"Max width"};
        constexpr auto kMaxHeightLabel {"Max height"};

        [[nodiscard]] std::size_t CountLimitedSettings(const ProjectSettings &settings)
        {
            const auto limited {LimitToDataFormat(settings)};
            const auto isMethodLimited {settings.pack.method != limited.pack.method};
            const std::array changes
            {
                settings.pack.canRotate != limited.pack.canRotate,
                isMethodLimited,
                settings.stack.shouldStackFlipped != limited.stack.shouldStackFlipped,
                settings.stack.shouldStackRotated != limited.stack.shouldStackRotated,
                !isMethodLimited && settings.trim.mode != limited.trim.mode
            };

            return static_cast<std::size_t>(std::ranges::count(changes, true));
        }

        [[nodiscard]] bool DrawSizeCombo(const char *const label, const char *const id, int &value, const char *const tooltip)
        {
            const auto previous {value};

            BeginField(label);

            if (BeginInkCombo(id, std::to_string(value).c_str()))
            {
                for (const auto size : kMaxSizes)
                {
                    if (DrawComboItem(std::to_string(size).c_str(), size == value))
                    {
                        value = size;
                    }
                }

                EndInkCombo();
            }

            ImGui::SetItemTooltip("%s", tooltip);
            return value != previous;
        }

        [[nodiscard]] bool DrawMaxSize(PackSettings &pack, Preferences &preferences)
        {
            BeginLinkedFields();
            ImGui::BeginDisabled(pack.fixedW > 0);
            const auto isWidthChanged {DrawSizeCombo(kMaxWidthLabel, "##maxW", pack.maxW, "Largest width the atlas can have")};
            ImGui::EndDisabled();
            ImGui::BeginDisabled(pack.fixedH > 0);
            const auto isHeightChanged {DrawSizeCombo(kMaxHeightLabel, "##maxH", pack.maxH, "Largest height the atlas can have")};
            ImGui::EndDisabled();

            if (EndLinkedFields("##linkMaxSize", kMaxWidthLabel, kMaxHeightLabel, preferences.isMaxSizeLinked))
            {
                SavePreferences(preferences);
            }

            ImGui::SetItemTooltip("%s", preferences.isMaxSizeLinked ? "Unlink max width and height" : "Link max width and height: changing one also changes the other");

            if (preferences.isMaxSizeLinked && isWidthChanged && pack.fixedH == 0)
            {
                pack.maxH = pack.maxW;
            }

            if (preferences.isMaxSizeLinked && isHeightChanged && pack.fixedW == 0)
            {
                pack.maxW = pack.maxH;
            }

            return isWidthChanged || isHeightChanged;
        }

        [[nodiscard]] bool DrawFixedField(const char *const label, const char *const id, int &value, std::string &text, const char *const tooltip)
        {
            BeginField(label);

            const auto wasChanged {DrawOptionalIntInput(id, value, text, kMaxSupportedAtlasSize, "auto")};

            ImGui::SetItemTooltip("%s", tooltip);
            return wasChanged;
        }

        [[nodiscard]] bool HasSlices(const ProjectSettings &settings) noexcept
        {
            return std::ranges::any_of(settings.spriteSlices, [](const auto &rule)
            {
                return rule.second.has_value();
            });
        }

        [[nodiscard]] bool DrawLimitedCheckbox(const char *const label, bool &isChecked, const bool isSupported, const char *const tooltip, const std::string &note)
        {
            BeginMuted(isChecked && !isSupported);

            const auto wasChanged {DrawInkCheckbox(label, isChecked)};

            EndMuted();
            ImGui::SetItemTooltip("%s", tooltip);

            if (isChecked && !isSupported)
            {
                DrawNote(note);
            }

            return wasChanged;
        }

        [[nodiscard]] bool DrawSizeConstraint(PackSettings &pack)
        {
            ImGui::BeginDisabled(pack.fixedW > 0 && pack.fixedH > 0);
            const auto wasChanged {DrawOptionCombo("Size constraints", "##constraint", kSizeConstraints, pack.constraint, "Sizes the atlas can have when PixelPack chooses them")};
            ImGui::EndDisabled();
            return wasChanged;
        }

        [[nodiscard]] std::string MakeLimitNote(const DataFormat format, const std::string_view text)
        {
            return std::format("{} {}", GetDataFormatLabel(format), text);
        }

        [[nodiscard]] bool DrawPackToggles(PackSettings &pack, const ProjectSettings &settings)
        {
            const auto format {settings.dataFormat};
            const auto support {GetFormatSupport(format)};
            auto wasChanged {false};

            wasChanged |= DrawInkCheckbox("Force squared", pack.shouldForceSquare);
            ImGui::SetItemTooltip("Make the atlas as wide as it is tall");
            wasChanged |= DrawInkCheckbox("Multipack", pack.canMultipack);
            ImGui::SetItemTooltip("Use as many atlases as the sprites need instead of failing when they do not fit");
            ImGui::BeginDisabled(pack.method == PlacingMethod::grid);
            wasChanged |= DrawLimitedCheckbox("Rotate sprites", pack.canRotate, support.canRotate, "Allow turning the sprites by 90 degrees to pack them tighter", MakeLimitNote(format, "cannot draw rotated regions: the sprites are packed upright."));
            ImGui::EndDisabled();

            if (pack.canRotate && support.canRotate && !support.canRotateSlices && HasSlices(settings))
            {
                DrawNote("9-slice sprites stay upright: libGDX cannot stretch a rotated one.");
            }

            return wasChanged;
        }

        [[nodiscard]] bool DrawStackToggles(StackSettings &stack, const DataFormat format)
        {
            const auto support {GetFormatSupport(format)};
            auto wasChanged {false};

            wasChanged |= DrawInkCheckbox("Stack identical sprites", stack.shouldStackIdentical);
            ImGui::SetItemTooltip("Store sprites with the same pixels only once");
            wasChanged |= DrawLimitedCheckbox("Stack flipped sprites", stack.shouldStackFlipped, support.canStackFlipped, "Store a sprite that is a horizontally or vertically flipped copy of another one only once; the JSON tells how to flip it", MakeLimitNote(format, "cannot flip a sprite: flipped copies are packed on their own."));
            wasChanged |= DrawLimitedCheckbox("Stack rotated sprites", stack.shouldStackRotated, support.canStackRotated, "Store a sprite that is a rotated copy of another one only once; the JSON tells how to rotate it", MakeLimitNote(format, "cannot turn a copy: rotated copies are packed on their own."));
            return wasChanged;
        }

        void DrawData(Document &doc)
        {
            const auto &settings {doc.GetSettings()};
            auto format {settings.dataFormat};
            auto layout {settings.layout};

            if (DrawOptionCombo("Data format", "##dataFormat", kDataFormats, format, "File the game reads to find each sprite in the atlas"))
            {
                doc.SetDataFormat(format);
            }

            if (const auto count {CountLimitedSettings(settings)}; count > 0)
            {
                DrawNote(MakeLimitNote(settings.dataFormat, std::format("cannot describe {} of the settings below; {} next to {} how PixelPack packs instead.", count == 1 ? "one" : std::to_string(count), count == 1 ? "the note says" : "the notes say", count == 1 ? "it" : "them")));
            }

            if (HasSlices(settings) && !GetFormatSupport(settings.dataFormat).canSlice)
            {
                DrawNote(MakeLimitNote(settings.dataFormat, "has no 9-slices: the sprites with one are packed and trimmed like any other."));
            }

            if (settings.dataFormat != DataFormat::json && settings.dataFormat != DataFormat::phaser)
            {
                return;
            }

            if (DrawOptionCombo("JSON layout", "##format", kJsonLayouts, layout, "Frames as a list (array) or keyed by sprite name (hash)"))
            {
                doc.SetLayout(layout);
            }
        }
    }

    void SettingsPanel::Draw(const ImRect &rect, Document &doc, Preferences &preferences)
    {
        if (BeginPane("##settings", rect, kPanePadding))
        {
            if (BeginSection("Data", false))
            {
                DrawData(doc);
            }

            EndSection();

            if (BeginSection("Texture", false))
            {
                DrawTexture(doc);
            }

            EndSection();

            if (BeginSection("Layout", true))
            {
                DrawLayout(doc, preferences);
            }

            EndSection();

            if (BeginSection("Sprites", false))
            {
                DrawSprites(doc);
            }

            EndSection();
        }

        EndPane();
    }

    void SettingsPanel::DrawTexture(Document &doc)
    {
        auto texture {doc.GetSettings().texture};
        auto format {texture.format};
        auto wasChanged {false};
        const auto IsPixelSupported = [&texture](const PixelFormat pixel)
        {
            return IsSupported(texture.format, pixel);
        };

        if (DrawOptionCombo("Texture format", "##textureFormat", kTextureFormats, format, "File format of the sprite sheet"))
        {
            preferredPixel = !isAdjusted || texture.pixel != adjustedPixel ? texture.pixel : preferredPixel;
            compressions[texture.format] = texture.compression;
            texture = ChangeTextureFormat(texture, format);

            if (const auto saved {compressions.find(format)}; saved != compressions.end())
            {
                texture.compression = saved->second;
            }

            isAdjusted = !IsSupported(format, preferredPixel);
            adjustedPixel = texture.pixel;
            texture.pixel = isAdjusted ? texture.pixel : preferredPixel;
            wasChanged = true;
        }

        if (const auto range {FindCompressionRange(texture.format)})
        {
            BeginField(range->label);
            wasChanged |= ImGui::SliderInt("##compression", &texture.compression, range->min, range->max, "%d", ImGuiSliderFlags_AlwaysClamp);
            ImGui::SetItemTooltip("%s", range->hint);
        }

        wasChanged |= DrawOptionCombo("Pixel format", "##pixelFormat", kPixelFormats, texture.pixel, "How the color and alpha of each pixel are stored", IsPixelSupported);
        wasChanged |= DrawOptionCombo("Transparency handling", "##transparency", kTransparencies, texture.transparency, "What happens to the color of transparent pixels");

        if (wasChanged)
        {
            doc.SetTexture(texture);
        }
    }

    void SettingsPanel::DrawLayout(Document &doc, Preferences &preferences)
    {
        auto pack {doc.GetSettings().pack};
        auto scale {doc.GetSettings().scale};
        auto scaleMode {doc.GetSettings().scaleMode};
        auto stack {doc.GetSettings().stack};
        auto isPackChanged {false};
        auto isScaleChanged {false};
        auto isStackChanged {false};

        BeginField("Scale (%)");
        isScaleChanged |= DrawIntStepper("##scale", scale, scaleText, kMinScale, kMaxScale);
        ImGui::SetItemTooltip("Size of the sprites in percent");
        ImGui::BeginDisabled(scale == kMaxScale);
        isScaleChanged |= DrawOptionCombo("Scale mode", "##scaleMode", kScaleModes, scaleMode, "Filter used to shrink the sprites");
        ImGui::EndDisabled();
        const auto &settings {doc.GetSettings()};
        const auto isPolygonLimited {pack.method == PlacingMethod::polygon && !GetFormatSupport(settings.dataFormat).canDrawPolygons};

        BeginMuted(isPolygonLimited);
        isPackChanged |= DrawOptionCombo("Placing method", "##method", kPlacingMethods, pack.method, "How the sprites are arranged in the atlas");
        EndMuted();

        if (isPolygonLimited)
        {
            DrawNote(MakeLimitNote(settings.dataFormat, "has no meshes: the sprites are packed as rectangles with MaxRects."));
        }

        ImGui::BeginDisabled(pack.method != PlacingMethod::maxRects);
        isPackChanged |= DrawOptionCombo("Heuristics", "##heuristic", kHeuristics, pack.heuristic, "How MaxRects chooses the free space for each sprite");
        ImGui::EndDisabled();
        isPackChanged |= DrawOptionCombo("Pack mode", "##packMode", kPackModes, pack.mode, "How hard PixelPack searches for the smallest atlas");
        isPackChanged |= DrawMaxSize(pack, preferences);
        isPackChanged |= DrawFixedField("Fixed width", "##fixedW", pack.fixedW, fixedWText, "Exact width of the atlas. Leave empty to let PixelPack choose it.");
        isPackChanged |= DrawFixedField("Fixed height", "##fixedH", pack.fixedH, fixedHText, "Exact height of the atlas. Leave empty to let PixelPack choose it.");

        isPackChanged |= DrawSizeConstraint(pack);
        isPackChanged |= DrawPackToggles(pack, settings);
        isStackChanged |= DrawStackToggles(stack, settings.dataFormat);

        if (isPackChanged)
        {
            doc.SetPacking(pack);
        }

        if (isScaleChanged)
        {
            doc.SetScaling(scale, scaleMode);
        }

        if (isStackChanged)
        {
            doc.SetStacking(stack);
        }
    }

    void SettingsPanel::DrawSprites(Document &doc)
    {
        auto pack {doc.GetSettings().pack};
        auto trim {doc.GetSettings().trim};
        auto extrude {doc.GetSettings().extrude};
        auto isPackChanged {false};
        auto isTrimChanged {false};
        const auto isPolygon {pack.method == PlacingMethod::polygon};
        auto mode {GetEffectiveTrimMode(doc.GetSettings())};
        const auto format {doc.GetSettings().dataFormat};
        const auto support {GetFormatSupport(format)};
        const auto isPolygonLimited {!isPolygon && mode == TrimMode::polygon && !support.canDrawPolygons};
        const auto isPositionLimited {mode == TrimMode::keepPosition && !support.canKeepPosition};

        ImGui::BeginDisabled(isPolygon);
        BeginMuted(isPolygonLimited || isPositionLimited);

        if (DrawOptionCombo("Trim mode", "##trimMode", kTrimModes, mode, isPolygon ? "The Polygon placing method always uses the polygon outline" : "What happens to the transparent border of each sprite"))
        {
            trim.mode = mode;
            isTrimChanged = true;
        }

        EndMuted();
        ImGui::EndDisabled();

        if (isPolygonLimited || isPositionLimited)
        {
            DrawNote(MakeLimitNote(format, isPolygonLimited ? "has no meshes: the sprites are trimmed as rectangles, like Trim." : "always keeps the original size: the sprites are exported like Trim."));
        }

        ImGui::BeginDisabled(mode == TrimMode::none);
        BeginField("Trim margin");
        isTrimChanged |= DrawIntStepper("##trimMargin", trim.margin, marginText, kMinTrimMargin, kMaxTrimMargin);
        ImGui::SetItemTooltip("Transparent pixels kept around the visible part of a trimmed sprite");
        BeginField("Transparency threshold");
        isTrimChanged |= DrawIntStepper("##threshold", trim.threshold, thresholdText, kMinThreshold, kMaxThreshold);
        ImGui::SetItemTooltip("Pixels with an alpha below this value (1 to 255) count as transparent when trimming");
        ImGui::EndDisabled();
        BeginField("Extrude");
        isTrimChanged |= DrawIntStepper("##extrude", extrude, extrudeText, 0, kMaxExtrude);
        ImGui::SetItemTooltip("Repeats the edge pixels of each sprite outwards, to avoid seams when the atlas is filtered or scaled");
        BeginField("Border padding");
        isPackChanged |= DrawIntStepper("##borderPadding", pack.borderPadding, borderText, 0, kMaxPadding);
        ImGui::SetItemTooltip("Empty pixels between the sprites and the edge of the atlas");
        BeginField("Shape padding");
        isPackChanged |= DrawIntStepper("##padding", pack.padding, paddingText, 0, kMaxPadding);
        ImGui::SetItemTooltip("Empty pixels between the sprites");

        if (auto disabledMode {doc.GetSettings().disabledMode}; DrawOptionCombo("Disabled sprites", "##disabledMode", kDisabledModes, disabledMode, "What happens to the sprites disabled in the Sprites view (Ctrl+D)"))
        {
            doc.SetDisabledMode(disabledMode);
        }

        if (isPackChanged)
        {
            doc.SetPacking(pack);
        }

        if (isTrimChanged)
        {
            doc.SetTrimming(trim, extrude);
        }
    }
}
