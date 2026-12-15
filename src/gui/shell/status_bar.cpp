#include "gui/shell/status_bar.hpp"
#include "gui/shell/panes.hpp"
#include "gui/widgets/theme.hpp"
#include "gui/widgets/widgets.hpp"

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kBarPadding {ImVec2 {18.0F, 0.0F}};
        constexpr auto kBytesPerMegabyte {1024.0 * 1024.0};
        constexpr auto kSpinnerRadiusRatio {0.4F};
        constexpr auto kSpinnerGap {14.0F};
        constexpr auto kReadoutGap {24.0F};
        constexpr auto kUndoGap {12.0F};

        [[nodiscard]] double ComputeOccupancy(const BuiltAtlas &built) noexcept
        {
            std::int64_t pixels {0};
            std::int64_t used {0};

            for (const auto &sheet : built.layout.sheets)
            {
                pixels += std::int64_t {sheet.w} * sheet.h;
            }

            for (std::size_t idx {0}; idx < built.links.size(); ++idx)
            {
                const auto &rect {built.layout.placements[idx].rect};
                used += built.links[idx].master == idx ? std::int64_t {rect.w} * rect.h : 0;
            }

            return 100.0 * static_cast<double>(used) / static_cast<double>(pixels);
        }

        [[nodiscard]] bool DrawUndoLink(const float height)
        {
            const auto textSize {ImGui::CalcTextSize("Undo")};

            ImGui::SameLine(0.0F, kUndoGap);
            ImGui::SetCursorPosY((height - textSize.y) / 2.0F);

            const auto isPressed {ImGui::InvisibleButton("##undo", textSize)};
            const auto min {ImGui::GetItemRectMin()};
            const auto color {ImGui::GetColorU32(ImGui::IsItemHovered() ? GetColors().overprint : GetColors().pinkInk)};
            auto *const drawList {ImGui::GetWindowDrawList()};

            drawList->AddText(min, color, "Undo");
            drawList->AddLine(ImVec2 {min.x, min.y + textSize.y}, ImVec2 {min.x + textSize.x, min.y + textSize.y}, color);
            ImGui::SetItemTooltip("Restore the sprites as they were before this change");
            return isPressed;
        }

        [[nodiscard]] std::string FormatReadout(const Document &doc)
        {
            const auto &built {doc.GetBuilt()};

            if (!built)
            {
                return {};
            }

            const auto &sheets {built->layout.sheets};
            const auto size {sheets.size() == 1 ? std::format("{}\u00d7{}", sheets[0].w, sheets[0].h) : std::format("{} sheets", sheets.size())};
            std::int64_t bytes {0};

            for (const auto &sheet : sheets)
            {
                bytes += std::int64_t {sheet.w} * sheet.h * GetBytesPerPixel(doc.GetSettings().texture.pixel);
            }

            const auto disabled {built->disabledCount > 0 ? std::format("  \u00b7  {} disabled", built->disabledCount) : std::string {}};
            return std::format("{}  \u00b7  {} sprites{}  \u00b7  {:.2f} MB  \u00b7  {:.1f}% used", size, CountEnabledSprites(*built), disabled, static_cast<double>(bytes) / kBytesPerMegabyte, ComputeOccupancy(*built));
        }

        void DrawStatusText(const Status &status, const float height)
        {
            ImGui::PushFont(status.isError ? GetFonts().strong : GetFonts().body, kTextSize);
            ImGui::SetCursorPosY((height - ImGui::GetFontSize()) / 2.0F);
            ImGui::PushStyleColor(ImGuiCol_Text, status.isError ? GetColors().pinkInk : GetColors().ink);
            ImGui::TextUnformatted(status.text.c_str());
            ImGui::PopStyleColor();
            ImGui::PopFont();
        }
    }

    Command DrawStatusBar(const ImRect &rect, const Document &doc)
    {
        const auto height {rect.GetHeight()};
        auto command {Command::none};

        if (BeginPane("##statusBar", rect, kBarPadding, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
        {
            const auto info {FormatReadout(doc)};
            const auto radius {ImGui::GetFontSize() * kSpinnerRadiusRatio};
            const auto spinnerW {doc.IsBusy() ? 2.0F * radius + kSpinnerGap : 0.0F};
            const auto right {ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x};

            ImGui::PushFont(GetFonts().strong, kTextSize);
            DrawStatusText(doc.GetStatus(), height);

            if (doc.CanUndoDisabled() && DrawUndoLink(height))
            {
                command = Command::undoDisabled;
            }

            if (!info.empty())
            {
                const auto x {right - ImGui::CalcTextSize(info.c_str()).x - spinnerW};
                ImGui::SameLine(std::max(ImGui::GetCursorPosX() + kReadoutGap, x));
                ImGui::SetCursorPosY((height - ImGui::GetFontSize()) / 2.0F);
                ImGui::TextUnformatted(info.c_str());
            }

            if (doc.IsBusy())
            {
                const auto position {ImGui::GetWindowPos()};
                DrawSpinner(ImVec2 {position.x + right - radius, position.y + height / 2.0F}, radius);
            }

            ImGui::PopFont();
        }

        EndPane();
        return command;
    }
}
