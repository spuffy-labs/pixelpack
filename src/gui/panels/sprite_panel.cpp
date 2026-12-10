#include "gui/panels/sprite_panel.hpp"
#include "gui/panels/sprite_preview.hpp"
#include "gui/panels/toggle_buttons.hpp"
#include "gui/platform/utf8.hpp"
#include "gui/shell/panes.hpp"
#include "gui/widgets/theme.hpp"
#include "gui/widgets/widgets.hpp"
#include <cmath>
#include <iterator>
#include <span>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kMinZoom {0.05F};
        constexpr auto kMaxZoom {16.0F};
        constexpr auto kMaxFitZoom {8.0F};
        constexpr auto kZoomStep {1.25F};
        constexpr auto kWheelZoomStep {1.1F};
        constexpr auto kZoomBarWidth {226.0F};
        constexpr auto kZoomFieldWidth {84.0F};
        constexpr auto kControlExtraHeight {4.0F};
        constexpr auto kControlPaddingX {10.0F};
        constexpr auto kMinNameWidth {40.0F};
        constexpr auto kNameGap {12.0F};
        constexpr auto kHeaderBottomGap {8.0F};
        constexpr auto kPanePadding {ImVec2 {16.0F, 16.0F}};

        [[nodiscard]] bool IsSingleSprite(const Selection &selection, const std::span<const std::filesystem::path> items)
        {
            const auto shownPaths {selection.GetShown()};
            return items.size() == 1 && shownPaths.size() == 1 && shownPaths.front() == items.front();
        }

        [[nodiscard]] std::string FormatDetails(const Document &doc, const std::filesystem::path &path, const SpriteImage &image)
        {
            if (!image.isLoaded)
            {
                return "Loading\u2026";
            }

            const auto &settings {doc.GetSettings()};
            const auto packed {ComputePackedSize(settings, path, image.w, image.h)};
            const auto sizes {std::format("{}\u00d7{} image  \u00b7  {}\u00d7{} in the atlas", image.w, image.h, packed.w, packed.h)};
            const auto &built {doc.GetBuilt()};

            if (doc.IsBusy() || !built)
            {
                return sizes;
            }

            const auto sprite {std::ranges::find(built->sprites, path, &Sprite::path)};

            if (sprite == built->sprites.end())
            {
                return sizes;
            }

            return std::format("{}, sheet {}", sizes, built->layout.placements[static_cast<std::size_t>(sprite - built->sprites.begin())].sheet + 1);
        }
    }

    void SpritePanel::Draw(const ImRect &rect, const Document &doc, Selection &selection, SpriteImages &images)
    {
        if (BeginPane("##sprites", rect, kPanePadding, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
        {
            DrawContent(doc, selection, images);
        }

        EndPane();
    }

    void SpritePanel::DrawContent(const Document &doc, Selection &selection, SpriteImages &images)
    {
        const auto &paths {doc.GetSpritePaths()};
        std::vector<std::filesystem::path> items {};
        const auto IsShown = [&selection](const auto &path)
        {
            return selection.IsShown(path);
        };

        std::ranges::copy_if(paths, std::back_inserter(items), IsShown);

        if (paths.empty())
        {
            return DrawEmptyState("No sprites yet", "Add a smart folder to see its sprites here.");
        }

        if (items.empty())
        {
            return DrawEmptyState("Pick a sprite", "Select a sprite or a folder in the list on the left. Its settings are in the right column.");
        }

        if (IsSingleSprite(selection, items))
        {
            return DrawSingle(doc, items.front(), images);
        }

        DrawGrid(doc, items, selection, images);
    }

    void SpritePanel::DrawSingle(const Document &doc, const std::filesystem::path &path, SpriteImages &images)
    {
        const auto image {images.Request(path)};
        const auto details {FormatDetails(doc, path, image)};

        if (shown != path)
        {
            shown = path;
            isFit = true;
        }

        DrawSingleHeader(path, details);

        const auto &io {ImGui::GetIO()};
        ImGui::BeginChild("Sprite", ImVec2 {0.0F, 0.0F}, ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar | (io.KeyAlt ? ImGuiWindowFlags_NoScrollWithMouse : ImGuiWindowFlags_None));

        const auto size {image.isLoaded ? ImVec2 {static_cast<float>(image.w), static_cast<float>(image.h)} : ImVec2 {1.0F, 1.0F}};
        const auto available {ImGui::GetContentRegionAvail()};
        const auto isHovered {ImGui::IsWindowHovered() && ImGui::GetCurrentWindow()->InnerRect.Contains(io.MousePos)};
        UpdateSingleView(io, size, available, isHovered);

        const auto shownSize {ImVec2 {std::round(size.x * zoom), std::round(size.y * zoom)}};
        const auto cursor {ImGui::GetCursorScreenPos()};
        const auto min {ImVec2 {std::floor(cursor.x + 1.0F + std::max(0.0F, (available.x - 2.0F - shownSize.x) / 2.0F)), std::floor(cursor.y + 1.0F + std::max(0.0F, (available.y - 2.0F - shownSize.y) / 2.0F))}};
        const auto max {ImVec2 {min.x + shownSize.x, min.y + shownSize.y}};
        auto *const drawList {ImGui::GetWindowDrawList()};

        if (!image.isLoaded)
        {
            DrawSpritePlaceholder(drawList, image, ImGui::GetWindowPos(), ImVec2 {ImGui::GetWindowPos().x + ImGui::GetWindowWidth(), ImGui::GetWindowPos().y + ImGui::GetWindowHeight()});
            ImGui::EndChild();
            return;
        }

        DrawChecker(drawList, min, max);
        DrawSpriteImage(drawList, image, min, max);
        drawList->AddRect(ImVec2 {min.x - 1.0F, min.y - 1.0F}, ImVec2 {max.x + 1.0F, max.y + 1.0F}, ImGui::GetColorU32(GetColors().blue));
        ImGui::SetCursorScreenPos(cursor);
        ImGui::Dummy(ImVec2 {shownSize.x + 2.0F + (min.x - cursor.x - 1.0F), shownSize.y + 2.0F + (min.y - cursor.y - 1.0F)});
        ImGui::EndChild();
    }

    void SpritePanel::DrawSingleHeader(const std::filesystem::path &path, const std::string &details)
    {
        const auto top {ImGui::GetCursorPosY()};
        const auto name {ConvertToUtf8(path.filename())};
        const auto nameMin {ImGui::GetCursorScreenPos()};
        const auto nameEnd {std::max(nameMin.x + kMinNameWidth, ImGui::GetWindowPos().x + ImGui::GetContentRegionMax().x - kZoomBarWidth - kNameGap)};

        ImGui::PushFont(GetFonts().heavy, kSectionSize);
        ImGui::Dummy(ImVec2 {nameEnd - nameMin.x, ImGui::GetTextLineHeight()});
        ImGui::PushStyleColor(ImGuiCol_Text, GetColors().blue);
        ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), nameMin, ImVec2 {nameEnd, ImGui::GetItemRectMax().y}, nameEnd, name.c_str(), nullptr, nullptr);
        ImGui::PopStyleColor();

        const auto isClipped {ImGui::CalcTextSize(name.c_str()).x > nameEnd - nameMin.x};
        ImGui::PopFont();

        if (isClipped)
        {
            ImGui::SetItemTooltip("%s", name.c_str());
        }

        ImGui::PushFont(GetFonts().body, kSmallTextSize + 1.0F);
        ImGui::PushStyleColor(ImGuiCol_Text, GetColors().mutedInk);
        ImGui::TextUnformatted(details.c_str());
        ImGui::PopStyleColor();
        ImGui::PopFont();

        const auto bottom {ImGui::GetCursorPosY()};
        ImGui::SetCursorPos(ImVec2 {std::max(ImGui::GetCursorPosX(), ImGui::GetContentRegionMax().x - kZoomBarWidth), top});
        DrawZoomBar();
        ImGui::SetCursorPosY(std::max(bottom, ImGui::GetCursorPosY()) + kHeaderBottomGap);
    }

    void SpritePanel::UpdateSingleView(const ImGuiIO &io, const ImVec2 size, const ImVec2 available, const bool isHovered)
    {
        if (isFit)
        {
            zoom = std::clamp(std::min({(available.x - 2.0F) / std::max(size.x, 1.0F), (available.y - 2.0F) / std::max(size.y, 1.0F), kMaxFitZoom}), kMinZoom, kMaxZoom);
        }

        if (isHovered && io.KeyAlt && io.MouseWheel != 0.0F)
        {
            const auto previous {zoom};
            const auto local {ImVec2 {io.MousePos.x - ImGui::GetWindowPos().x, io.MousePos.y - ImGui::GetWindowPos().y}};
            SetZoom(zoom * (io.MouseWheel > 0.0F ? kWheelZoomStep : 1.0F / kWheelZoomStep));

            const auto ratio {zoom / previous};
            ImGui::SetScrollX((ImGui::GetScrollX() + local.x) * ratio - local.x);
            ImGui::SetScrollY((ImGui::GetScrollY() + local.y) * ratio - local.y);
        }

        isPanning = (isPanning || (isHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Middle))) && ImGui::IsMouseDown(ImGuiMouseButton_Middle);

        if (isPanning)
        {
            ImGui::SetScrollX(ImGui::GetScrollX() - io.MouseDelta.x);
            ImGui::SetScrollY(ImGui::GetScrollY() - io.MouseDelta.y);
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
        }
    }

    void SpritePanel::SetZoom(const float value)
    {
        zoom = std::clamp(value, kMinZoom, kMaxZoom);
        isFit = false;
    }

    void SpritePanel::DrawZoomBar()
    {
        const auto height {ImGui::GetFrameHeight() + kControlExtraHeight};
        const auto square {ImVec2 {height, height}};
        const auto zoomText {std::format("{:.2f}\u00d7", zoom)};

        ImGui::PushFont(GetFonts().strong, kTextSize);
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2 {-1.0F, 0.0F});
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2 {kControlPaddingX, (height - ImGui::GetFontSize()) / 2.0F});
        ImGui::Dummy(ImVec2 {kZoomFieldWidth, height});

        const auto min {ImGui::GetItemRectMin()};
        const auto max {ImGui::GetItemRectMax()};
        const auto textW {ImGui::CalcTextSize(zoomText.c_str()).x};
        auto *const drawList {ImGui::GetWindowDrawList()};

        drawList->AddRect(min, max, ImGui::GetColorU32(GetColors().blue), 3.0F);
        drawList->AddText(ImVec2 {min.x + (max.x - min.x - textW) / 2.0F, min.y + (height - ImGui::GetFontSize()) / 2.0F}, ImGui::GetColorU32(GetColors().ink), zoomText.c_str());
        ImGui::SetItemTooltip("Zoom");
        ImGui::SameLine();

        if (DrawStepButton("##zoomOut", false, square))
        {
            SetZoom(zoom / kZoomStep);
        }

        ImGui::SetItemTooltip("Zoom out (Alt + mouse wheel)");
        ImGui::SameLine();

        if (DrawStepButton("##zoomIn", true, square))
        {
            SetZoom(zoom * kZoomStep);
        }

        ImGui::SetItemTooltip("Zoom in (Alt + mouse wheel)");
        ImGui::SameLine();

        if (DrawSegmentButton("1:1", !isFit && zoom == 1.0F, height))
        {
            SetZoom(1.0F);
        }

        ImGui::SetItemTooltip("One image pixel per screen pixel");
        ImGui::SameLine();

        if (DrawSegmentButton("Fit", isFit, height))
        {
            isFit = !isFit;
        }

        ImGui::SetItemTooltip("Fit the sprite in the panel");
        ImGui::PopStyleVar(2);
        ImGui::PopFont();
    }
}
