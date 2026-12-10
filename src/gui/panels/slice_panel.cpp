#include "gui/panels/slice_panel.hpp"
#include "gui/panels/slice_widgets.hpp"
#include "gui/panels/sprite_preview.hpp"
#include "gui/panels/toggle_buttons.hpp"
#include "gui/platform/utf8.hpp"
#include "gui/shell/panes.hpp"
#include "gui/widgets/theme.hpp"
#include "gui/widgets/widgets.hpp"
#include <cfloat>
#include <cmath>
#include <iterator>
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        enum class Guide
        {
            left,
            top,
            right,
            bottom
        };

        constexpr std::array kGuides {Guide::left, Guide::top, Guide::right, Guide::bottom};
        constexpr auto kPanePadding {ImVec2 {16.0F, 16.0F}};
        constexpr auto kMaxZoom {32.0F};
        constexpr auto kGuideReach {12.0F};
        constexpr auto kGuideGrab {5.0F};
        constexpr auto kHandleSize {7.0F};
        constexpr auto kLabelGap {6.0F};
        constexpr auto kAreaGap {32.0F};
        constexpr auto kEditorShare {0.5F};
        constexpr auto kBandAlpha {0.16F};
        constexpr auto kHeaderBottomGap {8.0F};
        constexpr auto kBarGap {12.0F};
        constexpr auto kControlsGap {14.0F};
        constexpr auto kControlRows {7.0F};
        constexpr std::size_t kListedCopies {4};
        constexpr auto kAddButtonSize {ImVec2 {200.0F, 54.0F}};

        struct Frame
        {
            float zoom {1.0F};
            ImVec2 min {};
            ImVec2 max {};
        };

        struct Split
        {
            ImRect editor {};
            ImRect preview {};
            ImVec2 ruleFrom {};
            ImVec2 ruleTo {};
        };

        [[nodiscard]] int &SelectInset(Insets &insets, const Guide guide) noexcept
        {
            switch (guide)
            {
            case Guide::left: return insets.left;
            case Guide::top: return insets.top;
            case Guide::right: return insets.right;
            case Guide::bottom: return insets.bottom;
            }

            std::unreachable();
        }

        [[nodiscard]] float ComputeGuidePosition(const Guide guide, const Frame &frame, const float offset) noexcept
        {
            switch (guide)
            {
            case Guide::left: return frame.min.x + offset;
            case Guide::top: return frame.min.y + offset;
            case Guide::right: return frame.max.x - offset;
            case Guide::bottom: return frame.max.y - offset;
            }

            std::unreachable();
        }

        [[nodiscard]] float ComputeGuideDistance(const Guide guide, const Frame &frame, const ImVec2 mouse) noexcept
        {
            switch (guide)
            {
            case Guide::left: return mouse.x - frame.min.x;
            case Guide::top: return mouse.y - frame.min.y;
            case Guide::right: return frame.max.x - mouse.x;
            case Guide::bottom: return frame.max.y - mouse.y;
            }

            std::unreachable();
        }

        [[nodiscard]] bool IsVertical(const Guide guide) noexcept
        {
            return guide == Guide::left || guide == Guide::right;
        }

        [[nodiscard]] bool DrawMiddleSlider(const char *const label, const char *const id, int &value, const int length, const SliceFill fill)
        {
            const auto isTiled {fill != SliceFill::stretch};
            const auto isLocked {isTiled || length <= 1};
            const auto maximum {std::max(length, 1)};
            auto shown {isLocked || value <= 0 || value >= length ? maximum : value};
            const auto *const format {shown >= length ? "%d px (whole)" : "%d px"};

            BeginField(label);
            ImGui::BeginDisabled(isLocked);
            ImGui::SetNextItemWidth(-FLT_MIN);

            ImGui::PushItemFlag(ImGuiItemFlags_LiveEditOnInputScalar, true);

            const auto isChanged {ImGui::SliderInt(id, &shown, 1, maximum, format, ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp)};
            const auto isActive {ImGui::IsItemActive()};

            ImGui::PopItemFlag();
            ImGui::EndDisabled();
            ImGui::SetItemTooltip("%s", isTiled ? "A tile fill repeats the middle as it is, so it is stored whole" : "Pixels of the middle kept in the atlas; the game stretches them back. Fewer pixels save space but can soften gradients. Ctrl+click to type a value");

            if (isChanged)
            {
                value = shown >= length ? 0 : shown;
            }

            return isActive;
        }

        [[nodiscard]] Guide FindOpposite(const Guide guide) noexcept
        {
            switch (guide)
            {
            case Guide::left: return Guide::right;
            case Guide::top: return Guide::bottom;
            case Guide::right: return Guide::left;
            case Guide::bottom: return Guide::top;
            }

            std::unreachable();
        }

        [[nodiscard]] const char *GetGuideName(const Guide guide) noexcept
        {
            switch (guide)
            {
            case Guide::left: return "Left";
            case Guide::top: return "Top";
            case Guide::right: return "Right";
            case Guide::bottom: return "Bottom";
            }

            std::unreachable();
        }

        [[nodiscard]] const char *GetGuideId(const Guide guide) noexcept
        {
            switch (guide)
            {
            case Guide::left: return "##guideLeft";
            case Guide::top: return "##guideTop";
            case Guide::right: return "##guideRight";
            case Guide::bottom: return "##guideBottom";
            }

            std::unreachable();
        }

        [[nodiscard]] Frame ComputeFrame(const ImRect &area, const int w, const int h) noexcept
        {
            const auto zoom {ComputeFitZoom(ImVec2 {area.GetWidth() - 2.0F * kGuideReach, area.GetHeight() - 2.0F * kGuideReach}, w, h, kMaxZoom)};
            const auto size {ImVec2 {static_cast<float>(w) * zoom, static_cast<float>(h) * zoom}};
            const auto center {area.GetCenter()};
            const auto min {ImVec2 {std::floor(center.x - size.x / 2.0F), std::floor(center.y - size.y / 2.0F)}};
            return {.zoom = zoom, .min = min, .max = ImVec2 {min.x + size.x, min.y + size.y}};
        }

        [[nodiscard]] Split SplitArea(const ImRect &area) noexcept
        {
            if (area.GetWidth() >= area.GetHeight())
            {
                const auto edge {std::floor(area.Min.x + (area.GetWidth() - kAreaGap) * kEditorShare)};
                const auto rule {edge + kAreaGap / 2.0F};
                return {.editor = {area.Min, ImVec2 {edge, area.Max.y}}, .preview = {ImVec2 {edge + kAreaGap, area.Min.y}, area.Max}, .ruleFrom = {rule, area.Min.y}, .ruleTo = {rule, area.Max.y}};
            }

            const auto edge {std::floor(area.Min.y + (area.GetHeight() - kAreaGap) * kEditorShare)};
            const auto rule {edge + kAreaGap / 2.0F};
            return {.editor = {area.Min, ImVec2 {area.Max.x, edge}}, .preview = {ImVec2 {area.Min.x, edge + kAreaGap}, area.Max}, .ruleFrom = {area.Min.x, rule}, .ruleTo = {area.Max.x, rule}};
        }

        [[nodiscard]] std::string FormatDetails(const SpriteImage &image, const std::optional<NineSlice> &slice, const Image *const packedImage)
        {
            if (!image.isLoaded)
            {
                return "Loading\u2026";
            }

            if (!slice)
            {
                return std::format("{}\u00d7{} image  \u00b7  no 9-slice", image.w, image.h);
            }

            const auto &borders {slice->borders};
            const auto isSmaller {packedImage && (packedImage->w != image.w || packedImage->h != image.h)};
            const auto packedText {isSmaller ? std::format("  \u00b7  {}\u00d7{} in the atlas", packedImage->w, packedImage->h) : std::string {}};
            return std::format("{}\u00d7{} image  \u00b7  borders {}, {}, {}, {}  \u00b7  middle {}\u00d7{}{}", image.w, image.h, borders.left, borders.top, borders.right, borders.bottom, image.w - borders.left - borders.right, image.h - borders.top - borders.bottom, packedText);
        }

        [[nodiscard]] std::string ListCopies(const std::span<const std::filesystem::path> paths)
        {
            std::string text {};

            for (std::size_t idx {0}; idx < std::min(paths.size(), kListedCopies); ++idx)
            {
                text += std::format("{}{}", text.empty() ? "" : ", ", ConvertToUtf8(paths[idx].parent_path().filename() / paths[idx].filename()));
            }

            return paths.size() > kListedCopies ? std::format("{} and {} more", text, paths.size() - kListedCopies) : text;
        }

        void DrawHeader(const std::filesystem::path &path, const std::string &details)
        {
            const auto name {ConvertToUtf8(path.filename())};
            ImGui::PushFont(GetFonts().heavy, kSectionSize);
            ImGui::PushStyleColor(ImGuiCol_Text, GetColors().blue);
            ImGui::TextUnformatted(name.c_str());
            ImGui::PopStyleColor();
            ImGui::PopFont();
            ImGui::PushFont(GetFonts().body, kSmallTextSize + 1.0F);
            ImGui::PushStyleColor(ImGuiCol_Text, GetColors().mutedInk);
            ImGui::TextUnformatted(details.c_str());
            ImGui::PopStyleColor();
            ImGui::PopFont();
            ImGui::Dummy(ImVec2 {0.0F, kHeaderBottomGap});
        }

        void DrawFramedImage(ImDrawList *const drawList, const SpriteImage &image, const Frame &frame)
        {
            DrawChecker(drawList, frame.min, frame.max);
            DrawSpriteImage(drawList, image, frame.min, frame.max);
            drawList->AddRect(ImVec2 {frame.min.x - 1.0F, frame.min.y - 1.0F}, ImVec2 {frame.max.x + 1.0F, frame.max.y + 1.0F}, ImGui::GetColorU32(GetColors().blue));
        }

        void DrawStretchBands(ImDrawList *const drawList, const Frame &frame, const Insets &borders)
        {
            const auto color {ImGui::GetColorU32(GetColors().pink, kBandAlpha)};
            const auto left {frame.min.x + static_cast<float>(borders.left) * frame.zoom};
            const auto right {frame.max.x - static_cast<float>(borders.right) * frame.zoom};
            const auto top {frame.min.y + static_cast<float>(borders.top) * frame.zoom};
            const auto bottom {frame.max.y - static_cast<float>(borders.bottom) * frame.zoom};

            if (right > left)
            {
                drawList->AddRectFilled(ImVec2 {left, frame.min.y}, ImVec2 {right, frame.max.y}, color);
            }

            if (bottom > top)
            {
                drawList->AddRectFilled(ImVec2 {frame.min.x, top}, ImVec2 {frame.max.x, bottom}, color);
            }
        }

        void MoveGuide(const Guide guide, const Frame &frame, const SpriteImage &image, Insets &borders)
        {
            const auto &io {ImGui::GetIO()};
            const auto length {IsVertical(guide) ? image.w : image.h};
            const auto wanted {static_cast<int>(std::lround(ComputeGuideDistance(guide, frame, io.MousePos) / frame.zoom))};
            auto &own {SelectInset(borders, guide)};
            auto &opposite {SelectInset(borders, FindOpposite(guide))};

            if (io.KeyShift)
            {
                own = std::clamp(wanted, 0, length / 2);
                opposite = own;
                return;
            }

            own = std::clamp(wanted, 0, length - opposite);
        }

        void DrawGuideLine(ImDrawList *const drawList, const ImVec2 from, const ImVec2 to, const bool isHot, const bool isActive)
        {
            const auto color {ImGui::GetColorU32(isHot ? GetColors().pink : GetColors().blue)};
            const auto half {kHandleSize / 2.0F};
            drawList->AddLine(from, to, color, isActive ? 2.0F : 1.0F);

            for (const auto end : {from, to})
            {
                drawList->AddRectFilled(ImVec2 {end.x - half, end.y - half}, ImVec2 {end.x + half, end.y + half}, color, 1.5F);
            }
        }

        void DrawGuideValue(ImDrawList *const drawList, const ImVec2 from, const bool isVertical, const int value)
        {
            const auto text {std::to_string(value)};
            ImGui::PushFont(GetFonts().strong, kTextSize);
            const auto size {ImGui::CalcTextSize(text.c_str())};
            const auto at {isVertical ? ImVec2 {from.x + kLabelGap, from.y - size.y} : ImVec2 {from.x - size.x - kLabelGap, from.y - size.y}};
            drawList->AddText(at, ImGui::GetColorU32(GetColors().pinkInk), text.c_str());
            ImGui::PopFont();
        }

        [[nodiscard]] bool DrawGuide(const Guide guide, const Frame &frame, const SpriteImage &image, Insets &borders)
        {
            const auto isVertical {IsVertical(guide)};
            const auto position {ComputeGuidePosition(guide, frame, static_cast<float>(SelectInset(borders, guide)) * frame.zoom)};
            const auto from {isVertical ? ImVec2 {position, frame.min.y - kGuideReach} : ImVec2 {frame.min.x - kGuideReach, position}};
            const auto to {isVertical ? ImVec2 {position, frame.max.y + kGuideReach} : ImVec2 {frame.max.x + kGuideReach, position}};
            const auto grab {isVertical ? ImVec2 {kGuideGrab, 0.0F} : ImVec2 {0.0F, kGuideGrab}};

            ImGui::SetCursorScreenPos(ImVec2 {from.x - grab.x, from.y - grab.y});
            ImGui::InvisibleButton(GetGuideId(guide), ImVec2 {to.x - from.x + 2.0F * grab.x, to.y - from.y + 2.0F * grab.y});

            const auto isActive {ImGui::IsItemActive()};
            const auto isHot {isActive || ImGui::IsItemHovered()};

            if (isHot)
            {
                ImGui::SetMouseCursor(isVertical ? ImGuiMouseCursor_ResizeEW : ImGuiMouseCursor_ResizeNS);
            }

            if (isActive)
            {
                MoveGuide(guide, frame, image, borders);
            }

            ImGui::SetItemTooltip("%s border: %d px. Drag it; hold Shift to move the opposite border too", GetGuideName(guide), SelectInset(borders, guide));
            auto *const drawList {ImGui::GetWindowDrawList()};
            DrawGuideLine(drawList, from, to, isHot, isActive);

            if (isActive)
            {
                DrawGuideValue(drawList, from, isVertical, SelectInset(borders, guide));
            }

            return isActive;
        }

        [[nodiscard]] bool DrawEditor(const SpriteImage &image, NineSlice &slice, const Frame &frame)
        {
            auto *const drawList {ImGui::GetWindowDrawList()};
            auto isDragging {false};

            DrawFramedImage(drawList, image, frame);
            DrawStretchBands(drawList, frame, slice.borders);
            DrawPaddingBox(drawList, frame.min, frame.max, slice.padding, frame.zoom);

            for (const auto guide : kGuides)
            {
                isDragging = DrawGuide(guide, frame, image, slice.borders) || isDragging;
            }

            return isDragging;
        }

        void DrawUnsliced(Document &doc, const std::filesystem::path &path, const SpriteImage &image, const ImRect &area)
        {
            const auto content {DrawCaption(area, "No 9-slice yet: this sprite is packed and exported like any other.")};
            const auto buttonTop {content.Max.y - kAddButtonSize.y - kGuideReach};
            const auto frame {ComputeFrame(ImRect {content.Min, ImVec2 {content.Max.x, buttonTop - kGuideReach}}, image.w, image.h)};

            DrawFramedImage(ImGui::GetWindowDrawList(), image, frame);
            ImGui::SetCursorScreenPos(ImVec2 {std::floor(content.GetCenter().x - kAddButtonSize.x / 2.0F), buttonTop});

            if (DrawPinkButton("Add 9-slice", "", kAddButtonSize))
            {
                doc.SetSpriteSlice(std::span {&path, 1}, MakeSliceFromFile(path));
            }

            ImGui::SetItemTooltip("Starts from the repeating middle found in the image, or from thirds when there is none");
        }

        [[nodiscard]] bool DrawRemoveButton(const ImVec2 headerTop)
        {
            constexpr auto kLabel {"Remove 9-slice##remove"};
            const auto height {ComputeToolbarHeight()};
            const auto after {ImGui::GetCursorScreenPos()};
            BeginToolbar(height);

            const auto width {ImGui::CalcTextSize(kLabel, nullptr, true).x + 2.0F * kControlPaddingX};
            ImGui::SetCursorScreenPos(ImVec2 {ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x - width, headerTop.y});
            
            const auto isPressed {DrawSegmentButton(kLabel, false, height)};
            ImGui::SetItemTooltip("Pack and export this sprite like any other again. If its folder has a 9-slice, this sprite turns it off for itself");
            EndToolbar();
            ImGui::SetCursorScreenPos(after);
            return isPressed;
        }
    }

    void SlicePanel::Draw(const ImRect &rect, Document &doc, const Selection &selection, SpriteImages &images)
    {
        if (BeginPane("##slices", rect, kPanePadding, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
        {
            const auto paths {selection.GetPaths()};
            const auto &spritePaths {doc.GetSpritePaths()};

            if (paths.size() != 1 || paths.front() != shown)
            {
                CommitDraft(doc);
            }

            if (spritePaths.empty())
            {
                DrawEmptyState("No sprites yet", "Add a smart folder, then pick a sprite here to mark the borders that never stretch.");
            }
            else if (paths.size() != 1 || !std::ranges::contains(spritePaths, paths.front()))
            {
                DrawEmptyState("Pick a sprite", "Select one sprite in the list on the left to drag its borders here. With folders or several sprites selected, the right column gives them all the same 9-slice.");
            }
            else
            {
                DrawSprite(doc, paths.front(), images.Request(paths.front()));
            }
        }

        EndPane();
    }

    void SlicePanel::CommitDraft(Document &doc)
    {
        if (draft && !shown.empty() && draft != FindNineSlice(doc.GetSettings().spriteSlices, shown))
        {
            doc.SetSpriteSlice(std::span {&shown, 1}, *draft);
        }

        draft.reset();
    }

    bool SlicePanel::DrawMiddleControls(Document &doc, NineSlice &slice, const ImRect &area, const bool isCurrent)
    {
        const auto indent {area.Min.x - ImGui::GetWindowPos().x - ImGui::GetCursorStartPos().x};
        ImGui::PushClipRect(area.Min, area.Max, true);
        ImGui::Indent(indent);
        ImGui::SetCursorScreenPos(area.Min);
        DrawHeading("Middle in the atlas", GetFonts().heavy, kSheetTitleSize, GetColors().blue);

        auto isActive {false};

        if (source)
        {
            const auto &borders {slice.borders};

            isActive = DrawMiddleSlider("Width", "##middleW", slice.middleW, source->w - borders.left - borders.right, slice.fillX);
            isActive = DrawMiddleSlider("Height", "##middleH", slice.middleH, source->h - borders.top - borders.bottom, slice.fillY) || isActive;
            DrawMiddleActions(slice);
            preview.DrawStats(*source, isCurrent);
            DrawCopies(doc, slice);
        }
        else
        {
            ImGui::TextUnformatted("Can't read the image file to measure the middle.");
        }

        ImGui::Unindent(indent);
        ImGui::PopClipRect();
        return isActive;
    }

    void SlicePanel::DrawSprite(Document &doc, const std::filesystem::path &path, const SpriteImage &image)
    {
        if (shown != path)
        {
            shown = path;
            draft.reset();
            preview.Reset();
        }

        LoadSource(doc, path);

        const auto stored {FindNineSlice(doc.GetSettings().spriteSlices, path)};
        const auto slice {draft ? draft : stored};
        const auto isValid {slice && image.isLoaded && ValidateNineSlice(*slice, image.w, image.h)};
        const auto isCurrent {isValid && source && preview.Update(*source, *slice, draft.has_value())};
        const auto headerTop {ImGui::GetCursorScreenPos()};

        DrawHeader(path, FormatDetails(image, slice, isCurrent ? &preview.GetPackedImage() : nullptr));

        if (slice && DrawRemoveButton(headerTop))
        {
            draft.reset();
            doc.SetSpriteSlice(std::span {&path, 1}, std::nullopt);
        }

        const auto cursor {ImGui::GetCursorScreenPos()};
        const auto available {ImGui::GetContentRegionAvail()};
        const ImRect area {cursor, ImVec2 {cursor.x + available.x, cursor.y + available.y}};

        DrawSpriteArea(doc, Target {.isCurrent = isCurrent, .path = path, .image = image, .slice = slice, .stored = stored}, area);

        ImGui::SetCursorScreenPos(cursor);
        ImGui::Dummy(available);
    }

    void SlicePanel::DrawSpriteArea(Document &doc, const Target &target, const ImRect &area)
    {
        if (!target.image.isLoaded)
        {
            return DrawSpritePlaceholder(ImGui::GetWindowDrawList(), target.image, area.Min, area.Max);
        }

        if (!target.slice)
        {
            return DrawUnsliced(doc, target.path, target.image, area);
        }

        if (!ValidateNineSlice(*target.slice, target.image.w, target.image.h))
        {
            DrawCaptionText(area, "The 9-slice borders are larger than this sprite: lower them in the right column.");
            return;
        }

        DrawSliceEditor(doc, target, area);
    }

    void SlicePanel::DrawSliceEditor(Document &doc, const Target &target, const ImRect &area)
    {
        const auto &slice {*target.slice};
        const auto split {SplitArea(area)};
        const auto frame {ComputeFrame(DrawCaption(split.editor, "Drag the guides: the pink bands stretch or repeat, the corners stay sharp"), target.image.w, target.image.h)};
        const auto controlsTop {split.preview.Max.y - ImGui::GetFrameHeightWithSpacing() * kControlRows - kControlsGap};
        auto edited {slice};
        auto isEditing {DrawEditor(target.image, edited, frame)};

        ImGui::GetWindowDrawList()->AddLine(split.ruleFrom, split.ruleTo, ImGui::GetColorU32(GetColors().blue));
        preview.Draw(target.image, slice, ImRect {split.preview.Min, ImVec2 {split.preview.Max.x, controlsTop}}, frame.zoom, target.isCurrent);
        isEditing = DrawMiddleControls(doc, edited, ImRect {ImVec2 {split.preview.Min.x, controlsTop + kControlsGap}, split.preview.Max}, target.isCurrent) || isEditing;

        if (isEditing)
        {
            draft = edited;
            return;
        }

        if (edited != target.stored)
        {
            doc.SetSpriteSlice(std::span {&target.path, 1}, edited);
        }

        draft.reset();
    }

    void SlicePanel::LoadSource(const Document &doc, const std::filesystem::path &path)
    {
        if (path == sourcePath && doc.GetFilesRevision() == sourceRevision)
        {
            return;
        }

        auto image {ReadImage(path)};
        sourcePath = path;
        sourceRevision = doc.GetFilesRevision();
        source = image ? std::optional {std::move(*image)} : std::nullopt;
        preview.Invalidate();
    }

    void SlicePanel::DrawCopies(Document &doc, const NineSlice &slice)
    {
        const auto &copies {copyFinder.Find(doc, shown)};
        const auto &slices {doc.GetSettings().spriteSlices};
        std::vector<std::filesystem::path> pending {};
        const auto IsDifferent = [&slices, &slice](const auto &copy)
        {
            return FindNineSlice(slices, copy) != slice;
        };

        std::ranges::copy_if(copies, std::back_inserter(pending), IsDifferent);

        if (pending.empty())
        {
            return;
        }

        const auto text {std::format("{} identical {} still packed with another 9-slice or none", pending.size(), pending.size() == 1 ? "copy is" : "copies are")};
        const auto height {ComputeToolbarHeight()};

        ImGui::PushFont(GetFonts().body, kSmallTextSize + 1.0F);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(GetColors().pinkInk), "%s", text.c_str());
        ImGui::SetItemTooltip("%s", ListCopies(pending).c_str());
        ImGui::PopFont();
        BeginToolbar(height);

        if (DrawSegmentButton(std::format("Apply to the {}##copies", pending.size() == 1 ? "copy" : "copies").c_str(), false, height))
        {
            doc.SetSpriteSlice(pending, slice);
        }

        ImGui::SetItemTooltip("Gives %s this 9-slice. Identical sprites with the same 9-slice are stored once when Stack identical sprites is on", ListCopies(pending).c_str());
        EndToolbar();
    }

    void SlicePanel::DrawMiddleActions(NineSlice &slice)
    {
        const auto height {ComputeToolbarHeight()};
        const auto isFitting {fitJob.valid()};

        if (isFitting && fitJob.wait_for(std::chrono::seconds {0}) == std::future_status::ready)
        {
            const auto fitted {fitJob.get()};

            if (fitPath == shown && fitted.borders == slice.borders && fitted.fillX == slice.fillX && fitted.fillY == slice.fillY)
            {
                slice.middleW = fitted.middleW;
                slice.middleH = fitted.middleH;
            }
        }

        BeginToolbar(height);
        ImGui::BeginDisabled(isFitting);

        if (DrawSegmentButton(isFitting ? "Measuring\u2026##auto" : "Auto##auto", false, height))
        {
            fitPath = shown;
            fitJob = std::async(std::launch::async, [image = *source, slice, isSmoothFit = preview.IsSmooth()]
            {
                return FitNineSliceMiddle(image, slice, kInvisibleDifference, isSmoothFit);
            });
        }

        ImGui::EndDisabled();
        ImGui::SetItemTooltip("Finds the smallest middle that still looks the same: no pixel drifts more than %d/255 from the original", kInvisibleDifference);
        ImGui::SameLine();

        if (DrawSegmentButton("Whole", slice.middleW == 0 && slice.middleH == 0, height))
        {
            slice.middleW = 0;
            slice.middleH = 0;
        }

        ImGui::SetItemTooltip("Keep the whole middle: the atlas holds the sprite exactly as drawn");
        ImGui::SameLine(0.0F, kBarGap);

        if (DrawSegmentButton("Smooth", preview.IsSmooth(), height))
        {
            preview.ToggleSmooth();
        }

        ImGui::SetItemTooltip(preview.IsSmooth() ? "Preview and measure like a game with smooth (linear) texture filtering. Click for sharp (nearest) filtering, as for pixel art" : "Preview and measure like a game with sharp (nearest) texture filtering. Click for smooth (linear) filtering");
        EndToolbar();
    }

    NineSlice MakeSliceFromFile(const std::filesystem::path &path)
    {
        const auto image {ReadImage(path)};
        return image ? MakeDefaultNineSlice(*image) : NineSlice {};
    }
}
