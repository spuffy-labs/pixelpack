#pragma once

#include <imgui.h>
#include <imgui_internal.h>

namespace pixelpack::gui
{
    struct PaneRects
    {
        ImRect top {};
        ImRect folders {};
        ImRect atlas {};
        ImRect settings {};
        ImRect status {};
        ImRect info {};
    };

    class Panes
    {
    public:

        [[nodiscard]] PaneRects Arrange(const bool shouldReset);
        void DrawRules(const PaneRects &rects);

    private:

        float foldersShare {0.0F};
        float settingsShare {0.0F};
        bool isArranged {false};
    };

    [[nodiscard]] bool BeginPane(const char *const id, const ImRect &rect, const ImVec2 padding, const ImGuiWindowFlags extraFlags = ImGuiWindowFlags_None);
    void EndPane();
}
