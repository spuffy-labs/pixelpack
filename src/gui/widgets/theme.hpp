#pragma once

#include "core/option.hpp"
#include "gui/platform/gl_texture.hpp"
#include <imgui.h>
#include <array>
#include <expected>
#include <string>
#include <string_view>

namespace pixelpack::gui
{
    enum class Theme
    {
        light,
        dark
    };

    inline constexpr auto kTextSize {19.0F};
    inline constexpr auto kSmallTextSize {15.0F};
    inline constexpr auto kButtonTextSize {21.0F};
    inline constexpr auto kActionTextSize {23.0F};
    inline constexpr auto kSheetTitleSize {20.0F};
    inline constexpr auto kSectionSize {27.0F};
    inline constexpr auto kPaneTitleSize {32.0F};
    inline constexpr auto kWordmarkSize {60.0F};

    inline constexpr std::array kThemes
    {
        Option<Theme> {Theme::light, "light", "Light", "Dark ink on light paper"},
        Option<Theme> {Theme::dark, "dark", "Dark", "Light ink on dark paper"}
    };

    struct Palette
    {
        ImU32 paper {};
        ImU32 paperTint {};
        ImU32 ink {};
        ImU32 mutedInk {};
        ImU32 blue {};
        ImU32 pink {};
        ImU32 pinkInk {};
        ImU32 overprint {};
        ImU32 blueTint {};
        ImU32 overprintTint {};
        ImU32 pinkTint {};
        ImU32 onPink {};
        ImU32 checkerLight {};
        ImU32 checkerDark {};
    };

    struct Typefaces
    {
        ImFont *body {nullptr};
        ImFont *strong {nullptr};
        ImFont *heavy {nullptr};
        ImFont *wordmark {nullptr};
    };

    [[nodiscard]] Theme GetCurrentTheme() noexcept;
    [[nodiscard]] const Palette &GetColors() noexcept;
    [[nodiscard]] const Typefaces &GetFonts() noexcept;
    [[nodiscard]] std::string_view GetThemeName(const Theme theme) noexcept;
    [[nodiscard]] std::expected<Theme, std::string> ParseTheme(const std::string_view name);
    void ApplyTheme(const Theme theme);
    void SetTheme(const Theme theme);
    void DrawPaper(GlTexture &paper);
}
