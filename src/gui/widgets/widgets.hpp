#pragma once

#include "core/option.hpp"
#include <imgui.h>
#include <array>
#include <concepts>
#include <cstddef>
#include <string>

namespace pixelpack::gui
{
    using GlyphDrawer = void (*)(ImDrawList *, ImVec2, bool, ImU32);

    [[nodiscard]] bool BeginInkCombo(const char *const id, const char *const preview);
    [[nodiscard]] bool DrawComboItem(const char *const label, const bool isSelected);
    [[nodiscard]] bool BeginSection(const char *const label, const bool isOpenByDefault);
    [[nodiscard]] bool EndLinkedFields(const char *const id, const char *const firstLabel, const char *const secondLabel, bool &isLinked);
    [[nodiscard]] bool DrawAddFolderButton(const ImVec2 size);
    [[nodiscard]] bool DrawPinkButton(const char *const label, const char *const hint, const ImVec2 size);
    [[nodiscard]] bool DrawTextButton(const char *const label);
    [[nodiscard]] bool DrawLink(const char *const label);
    [[nodiscard]] bool DrawCrossButton(const char *const id, const float size);
    [[nodiscard]] bool DrawStepButton(const char *const id, const bool isPlus, const ImVec2 size);
    [[nodiscard]] bool DrawGlyphToggle(const char *const id, const ImVec2 size, bool &isOn, const GlyphDrawer DrawGlyph);
    [[nodiscard]] bool DrawInkCheckbox(const char *const label, bool &isChecked);
    [[nodiscard]] bool DrawIntStepper(const char *const id, int &value, std::string &text, const int min, const int max);
    [[nodiscard]] bool DrawOptionalIntInput(const char *const id, int &value, std::string &text, const int max, const char *const hint);
    [[nodiscard]] bool DrawScaleInput(const char *const id, double &value, std::string &text, const bool isMixed, const double min, const double max, const double step);

    template <typename T, std::size_t N>
    [[nodiscard]] bool DrawOptionCombo(const char *const label, const char *const id, const std::array<Option<T>, N> &options, T &value, const char *const tooltip, const std::predicate<T> auto &IsVisible);

    template <typename T, std::size_t N>
    [[nodiscard]] bool DrawOptionCombo(const char *const label, const char *const id, const std::array<Option<T>, N> &options, T &value, const char *const tooltip);

    void BeginTextureSampling(ImDrawList *const drawList);
    void BeginFilteredSampling(ImDrawList *const drawList, const bool isSmooth);
    void EndTextureSampling(ImDrawList *const drawList);
    void EndInkCombo();
    void DrawHeading(const char *const text, ImFont *const font, const float size, const ImU32 color);
    void EndSection();
    void DrawSpinner(const ImVec2 center, const float radius);
    void DrawChecker(ImDrawList *const drawList, const ImVec2 min, const ImVec2 max);
    void DrawEmptyState(const char *const title, const char *const detail);
    void DrawNote(const std::string &text);
    void BeginMuted(const bool isMuted);
    void EndMuted();
    void BeginField(const char *const label);
    void BeginLinkedFields();
    void DrawFolderGlyph(ImDrawList *const drawList, const ImVec2 min, const ImU32 color);
    void DrawFileGlyph(ImDrawList *const drawList, const ImVec2 min, const ImU32 color);
    void DrawChevron(ImDrawList *const drawList, const ImVec2 center, const float size, const bool isOpen, const ImU32 color);
    void DrawLinkGlyph(ImDrawList *const drawList, const ImVec2 center, const bool isLinked, const ImU32 color);
    void DrawTreeLabel(const char *const text, const bool isFolder, const ImU32 glyphColor);

}

#include "gui/widgets/widgets.tpp"
