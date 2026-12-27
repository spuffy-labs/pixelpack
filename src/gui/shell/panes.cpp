#include "gui/shell/panes.hpp"
#include "gui/widgets/theme.hpp"
#include <algorithm>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kTopBarHeight {82.0F};
        constexpr auto kStatusHeight {52.0F};
        constexpr auto kInfoHeight {30.0F};
        constexpr auto kDefaultFoldersShare {0.21F};
        constexpr auto kDefaultSettingsShare {0.2F};
        constexpr auto kMinFoldersWidth {240.0F};
        constexpr auto kMinSettingsWidth {300.0F};
        constexpr auto kMinAtlasWidth {320.0F};
        constexpr auto kGrabWidth {8.0F};
        constexpr auto kThickRuleWidth {2.0F};

        constexpr ImGuiWindowFlags kPaneFlags
        {
            ImGuiWindowFlags_NoTitleBar
            | ImGuiWindowFlags_NoResize
            | ImGuiWindowFlags_NoCollapse
            | ImGuiWindowFlags_NoMove
            | ImGuiWindowFlags_NoSavedSettings
            | ImGuiWindowFlags_NoBackground
            | ImGuiWindowFlags_NoDocking
            | ImGuiWindowFlags_NoBringToFrontOnFocus
        };

        constexpr ImGuiWindowFlags kSplitterFlags
        {
            ImGuiWindowFlags_NoDecoration
            | ImGuiWindowFlags_NoMove
            | ImGuiWindowFlags_NoSavedSettings
            | ImGuiWindowFlags_NoBackground
            | ImGuiWindowFlags_NoDocking
            | ImGuiWindowFlags_NoFocusOnAppearing
            | ImGuiWindowFlags_NoNav
        };

        [[nodiscard]] float DrawSplitter(const char *const id, const float x, const ImRect &span)
        {
            ImGui::SetNextWindowPos(ImVec2 {x - kGrabWidth / 2.0F, span.Min.y});
            ImGui::SetNextWindowSize(ImVec2 {kGrabWidth, span.GetHeight()});
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2 {0.0F, 0.0F});
            ImGui::Begin(id, nullptr, kSplitterFlags);
            ImGui::PopStyleVar();
            ImGui::InvisibleButton("##grab", ImVec2 {kGrabWidth, span.GetHeight()});

            const auto isActive {ImGui::IsItemActive()};
            const auto delta {isActive ? ImGui::GetIO().MouseDelta.x : 0.0F};

            if (isActive || ImGui::IsItemHovered())
            {
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
                ImGui::GetWindowDrawList()->AddLine(ImVec2 {x, span.Min.y}, ImVec2 {x, span.Max.y}, ImGui::GetColorU32(GetColors().pink), kThickRuleWidth);
            }

            ImGui::End();
            return delta;
        }
    }

    PaneRects Panes::Arrange(const bool shouldReset)
    {
        if (shouldReset || !isArranged)
        {
            foldersShare = kDefaultFoldersShare;
            settingsShare = kDefaultSettingsShare;
            isArranged = true;
        }

        const auto *const viewport {ImGui::GetMainViewport()};
        const auto min {viewport->WorkPos};
        const auto max {ImVec2 {min.x + viewport->WorkSize.x, min.y + viewport->WorkSize.y}};
        const auto width {viewport->WorkSize.x};
        const auto foldersW {std::clamp(width * foldersShare, kMinFoldersWidth, std::max(kMinFoldersWidth, width - kMinSettingsWidth - kMinAtlasWidth))};
        const auto settingsW {std::clamp(width * settingsShare, kMinSettingsWidth, std::max(kMinSettingsWidth, width - foldersW - kMinAtlasWidth))};
        const auto bodyTop {min.y + kTopBarHeight};

        if (width > 0.0F)
        {
            foldersShare = foldersW / width;
            settingsShare = settingsW / width;
        }

        const auto bodyBottom {std::max(bodyTop, max.y - kStatusHeight - kInfoHeight)};
        const auto infoTop {std::max(bodyBottom, max.y - kInfoHeight)};

        return PaneRects
        {
            .top = ImRect {min, ImVec2 {max.x, bodyTop}},
            .folders = ImRect {ImVec2 {min.x, bodyTop}, ImVec2 {min.x + foldersW, bodyBottom}},
            .atlas = ImRect {ImVec2 {min.x + foldersW, bodyTop}, ImVec2 {max.x - settingsW, bodyBottom}},
            .settings = ImRect {ImVec2 {max.x - settingsW, bodyTop}, ImVec2 {max.x, bodyBottom}},
            .status = ImRect {ImVec2 {min.x, bodyBottom}, ImVec2 {max.x, infoTop}},
            .info = ImRect {ImVec2 {min.x, infoTop}, max}
        };
    }

    void Panes::DrawRules(const PaneRects &rects)
    {
        auto *const drawList {ImGui::GetBackgroundDrawList()};
        const auto color {ImGui::GetColorU32(GetColors().blue)};
        const ImRect body {rects.folders.Min, rects.settings.Max};
        const auto width {ImGui::GetMainViewport()->WorkSize.x};

        drawList->AddLine(ImVec2 {rects.top.Min.x, rects.top.Max.y}, ImVec2 {rects.top.Max.x, rects.top.Max.y}, color, kThickRuleWidth);
        drawList->AddLine(ImVec2 {rects.status.Min.x, rects.status.Min.y}, ImVec2 {rects.status.Max.x, rects.status.Min.y}, color, kThickRuleWidth);
        drawList->AddLine(rects.info.Min, ImVec2 {rects.info.Max.x, rects.info.Min.y}, color);
        drawList->AddLine(ImVec2 {rects.atlas.Min.x, body.Min.y}, ImVec2 {rects.atlas.Min.x, body.Max.y}, color);
        drawList->AddLine(ImVec2 {rects.atlas.Max.x, body.Min.y}, ImVec2 {rects.atlas.Max.x, body.Max.y}, color);

        if (width <= 0.0F)
        {
            return;
        }

        foldersShare += DrawSplitter("##foldersSplitter", rects.atlas.Min.x, body) / width;
        settingsShare -= DrawSplitter("##settingsSplitter", rects.atlas.Max.x, body) / width;
    }

    bool BeginPane(const char *const id, const ImRect &rect, const ImVec2 padding, const ImGuiWindowFlags extraFlags)
    {
        ImGui::SetNextWindowPos(rect.Min);
        ImGui::SetNextWindowSize(rect.GetSize());
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, padding);

        const auto isVisible {ImGui::Begin(id, nullptr, kPaneFlags | extraFlags)};
        ImGui::PopStyleVar();
        return isVisible;
    }

    void EndPane()
    {
        ImGui::End();
    }
}
