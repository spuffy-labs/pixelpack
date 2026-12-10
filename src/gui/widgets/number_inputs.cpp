#include "gui/widgets/widgets.hpp"
#include <imgui_internal.h>
#include <imgui_stdlib.h>
#include <algorithm>
#include <charconv>
#include <format>
#include <system_error>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kMinFieldWidth {24.0F};
        constexpr auto kScalePrecision {1000.0};

        [[nodiscard]] int FilterDigits(ImGuiInputTextCallbackData *const data) noexcept
        {
            return data->EventChar >= '0' && data->EventChar <= '9' ? 0 : 1;
        }

        [[nodiscard]] int ParseClampedInt(const std::string &text, const int min, const int max)
        {
            auto parsed {min};
            const auto result {std::from_chars(text.data(), text.data() + text.size(), parsed)};
            return std::clamp(result.ec == std::errc::result_out_of_range ? max : parsed, min, max);
        }

        [[nodiscard]] double RoundScale(const double scale) noexcept
        {
            return std::round(scale * kScalePrecision) / kScalePrecision;
        }

        [[nodiscard]] bool DrawStepButtons(const ImVec2 buttonSize, const auto &canStep, const auto &applyStep)
        {
            const auto fieldMin {ImGui::GetItemRectMin()};
            const auto fieldMax {ImGui::GetItemRectMax()};
            auto isChanged {false};

            ImGui::SetCursorScreenPos(ImVec2 {fieldMax.x, fieldMin.y});
            ImGui::BeginDisabled(!canStep(false));

            if (DrawStepButton("##less", false, buttonSize))
            {
                applyStep(false);
                isChanged = true;
            }

            ImGui::EndDisabled();
            ImGui::SetCursorScreenPos(ImVec2 {fieldMax.x + buttonSize.x, fieldMin.y});
            ImGui::BeginDisabled(!canStep(true));

            if (DrawStepButton("##more", true, buttonSize))
            {
                applyStep(true);
                isChanged = true;
            }

            ImGui::EndDisabled();
            return isChanged;
        }

        [[nodiscard]] ImVec2 ComputeStepButtonSize()
        {
            return ImVec2 {ImGui::GetFrameHeight(), ImGui::GetFrameHeight()};
        }

        void SetStepperFieldWidth(const ImVec2 buttonSize)
        {
            ImGui::SetNextItemWidth(std::max(ImGui::GetContentRegionAvail().x - 2.0F * buttonSize.x, kMinFieldWidth));
        }
    }

    bool DrawIntStepper(const char *const id, int &value, std::string &text, const int min, const int max)
    {
        auto isChanged {false};

        ImGui::BeginGroup();
        ImGui::PushID(id);

        const auto fieldId {ImGui::GetID("##field")};
        const auto buttonSize {ComputeStepButtonSize()};

        if (ImGui::GetActiveID() != fieldId)
        {
            text = std::to_string(value);
        }

        SetStepperFieldWidth(buttonSize);

        if (ImGui::InputText("##field", &text, ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_CallbackCharFilter, FilterDigits))
        {
            value = ParseClampedInt(text, min, max);
            isChanged = true;
        }

        const auto CanStep = [&value, min, max](const bool isPlus)
        {
            return isPlus ? value < max : value > min;
        };

        const auto ApplyStep = [&value](const bool isPlus)
        {
            isPlus ? ++value : --value;
        };

        isChanged |= DrawStepButtons(buttonSize, CanStep, ApplyStep);
        ImGui::PopID();
        ImGui::EndGroup();
        return isChanged;
    }

    bool DrawOptionalIntInput(const char *const id, int &value, std::string &text, const int max, const char *const hint)
    {
        if (ImGui::GetActiveID() != ImGui::GetID(id))
        {
            text = value > 0 ? std::to_string(value) : std::string {};
        }

        if (!ImGui::InputTextWithHint(id, hint, &text, ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_CallbackCharFilter, FilterDigits))
        {
            return false;
        }

        value = ParseClampedInt(text, 0, max);
        return true;
    }

    bool DrawScaleInput(const char *const id, double &value, std::string &text, const bool isMixed, const double min, const double max, const double step)
    {
        auto isChanged {false};

        ImGui::BeginGroup();
        ImGui::PushID(id);

        const auto fieldId {ImGui::GetID("##field")};
        const auto buttonSize {ComputeStepButtonSize()};

        if (ImGui::GetActiveID() != fieldId)
        {
            text = isMixed ? std::string {} : std::format("{:g}", value);
        }

        SetStepperFieldWidth(buttonSize);
        ImGui::InputTextWithHint("##field", "Mixed", &text, ImGuiInputTextFlags_CharsDecimal);

        if (ImGui::IsItemDeactivatedAfterEdit())
        {
            auto parsed {value};
            const auto result {std::from_chars(text.data(), text.data() + text.size(), parsed)};

            if (result.ec == std::errc {})
            {
                value = std::clamp(RoundScale(parsed), min, max);
                isChanged = true;
            }
        }

        const auto CanStep = [&value, isMixed, min, max](const bool isPlus)
        {
            return isMixed || (isPlus ? value < max : value > min);
        };

        const auto ApplyStep = [&value, min, max, step](const bool isPlus)
        {
            const auto direction {isPlus ? 1.0 : -1.0};
            value = std::clamp(RoundScale((std::round(value / step) + direction) * step), min, max);
        };

        isChanged |= DrawStepButtons(buttonSize, CanStep, ApplyStep);
        ImGui::PopID();
        ImGui::EndGroup();
        return isChanged;
    }
}
