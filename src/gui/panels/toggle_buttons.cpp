#include "gui/panels/toggle_buttons.hpp"
#include "gui/widgets/theme.hpp"
#include <algorithm>
#include <array>
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kHandSize {ImVec2 {15.0F, 17.0F}};
        constexpr auto kFingerWidth {2.0F};
        constexpr auto kFingerBottom {10.0F};

        constexpr std::array kHandFingers
        {
            std::pair {4.0F, 3.0F},
            std::pair {7.0F, 0.0F},
            std::pair {10.0F, 1.0F},
            std::pair {13.0F, 3.0F}
        };

        constexpr std::array kHandThumb
        {
            ImVec2 {2.0F, 8.0F},
            ImVec2 {6.0F, 12.0F},
            ImVec2 {4.0F, 14.0F},
            ImVec2 {0.0F, 9.0F}
        };

        void DrawHandGlyph(ImDrawList *const drawList, const ImVec2 center, const ImU32 color)
        {
            const ImVec2 origin {center.x - kHandSize.x / 2.0F, center.y - kHandSize.y / 2.0F};
            const auto ToPoint = [origin](const float x, const float y)
            {
                return ImVec2 {origin.x + x, origin.y + y};
            };

            for (const auto &[x, top] : kHandFingers)
            {
                drawList->AddRectFilled(ToPoint(x, top), ToPoint(x + kFingerWidth, kFingerBottom), color, 1.0F);
            }

            drawList->AddRectFilled(ToPoint(4.0F, 8.0F), ToPoint(kHandSize.x, kHandSize.y), color, 3.0F);

            std::array<ImVec2, kHandThumb.size()> thumb {};
            std::ranges::transform(kHandThumb, thumb.begin(), [&ToPoint](const ImVec2 &point)
            {
                return ToPoint(point.x, point.y);
            });
            
            drawList->AddConvexPolyFilled(thumb.data(), static_cast<int>(thumb.size()), color);
        }
    }

    bool DrawSegmentButton(const char *const label, const bool isOn, const float height)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, isOn ? GetColors().pinkTint : IM_COL32(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Text, isOn ? GetColors().pinkInk : GetColors().ink);

        const auto isPressed {ImGui::Button(label, ImVec2 {0.0F, height})};
        ImGui::PopStyleColor(2);
        return isPressed;
    }

    void DrawHandToggle(const char *const id, bool &isOn, const ImVec2 size)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, isOn ? GetColors().pinkTint : IM_COL32(0, 0, 0, 0));

        if (ImGui::Button(id, size))
        {
            isOn = !isOn;
        }

        ImGui::PopStyleColor();
        const auto min {ImGui::GetItemRectMin()};
        const auto max {ImGui::GetItemRectMax()};
        DrawHandGlyph(ImGui::GetWindowDrawList(), ImVec2 {(min.x + max.x) / 2.0F, (min.y + max.y) / 2.0F}, ImGui::GetColorU32(isOn ? GetColors().pinkInk : GetColors().ink));
    }
}
