#include "gui/widgets/theme.hpp"
#include "gui/assets/assets.hpp"
#include "gui/widgets/widgets.hpp"

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kPaperTile {256.0F};

        constexpr Palette kLightPalette
        {
            .paper = IM_COL32(242, 237, 228, 255),
            .paperTint = IM_COL32(255, 255, 255, 255),
            .ink = IM_COL32(16, 22, 70, 255),
            .mutedInk = IM_COL32(95, 90, 112, 255),
            .blue = IM_COL32(10, 96, 180, 255),
            .pink = IM_COL32(248, 56, 160, 255),
            .pinkInk = IM_COL32(204, 16, 112, 255),
            .overprint = IM_COL32(96, 46, 140, 255),
            .blueTint = IM_COL32(10, 96, 180, 36),
            .overprintTint = IM_COL32(96, 46, 140, 34),
            .pinkTint = IM_COL32(248, 56, 160, 40),
            .onPink = IM_COL32(255, 255, 255, 255),
            .checkerLight = IM_COL32(250, 248, 243, 255),
            .checkerDark = IM_COL32(222, 226, 228, 255),
        };

        constexpr Palette kDarkPalette
        {
            .paper = IM_COL32(25, 23, 33, 255),
            .paperTint = IM_COL32(28, 26, 37, 255),
            .ink = IM_COL32(238, 232, 220, 255),
            .mutedInk = IM_COL32(168, 162, 182, 255),
            .blue = IM_COL32(104, 168, 240, 255),
            .pink = IM_COL32(248, 56, 160, 255),
            .pinkInk = IM_COL32(228, 36, 140, 255),
            .overprint = IM_COL32(190, 146, 240, 255),
            .blueTint = IM_COL32(104, 168, 240, 40),
            .overprintTint = IM_COL32(190, 146, 240, 38),
            .pinkTint = IM_COL32(248, 56, 160, 56),
            .onPink = IM_COL32(255, 255, 255, 255),
            .checkerLight = IM_COL32(52, 50, 62, 255),
            .checkerDark = IM_COL32(40, 38, 50, 255),
        };

        Typefaces typefaces {};

        Theme currentTheme {Theme::light};

        [[nodiscard]] ImFont *AddFont(const std::span<const std::uint8_t> data)
        {
            ImFontConfig config {};
            config.FontDataOwnedByAtlas = false;
            return ImGui::GetIO().Fonts->AddFontFromMemoryTTF(const_cast<std::uint8_t *>(data.data()), static_cast<int>(data.size()), kTextSize, &config);
        }

        [[nodiscard]] ImVec4 ConvertColor(const ImU32 color)
        {
            return ImGui::ColorConvertU32ToFloat4(color);
        }

        [[nodiscard]] ImVec4 ConvertColorWithAlpha(const ImU32 color, const float alpha)
        {
            auto value {ConvertColor(color)};
            value.w = alpha;
            return value;
        }

        void LoadFonts()
        {
            typefaces.body = AddFont(assets::GetBodyFont());
            typefaces.strong = AddFont(assets::GetStrongFont());
            typefaces.heavy = AddFont(assets::GetHeavyFont());
            typefaces.wordmark = AddFont(assets::GetWordmarkFont());
            ImGui::GetIO().FontDefault = typefaces.body;
        }

        void ApplyMetrics(ImGuiStyle &style)
        {
            style.FontSizeBase = kTextSize;
            style.WindowPadding = ImVec2 {18.0F, 14.0F};
            style.WindowMinSize = ImVec2 {1.0F, 1.0F};
            style.FramePadding = ImVec2 {10.0F, 7.0F};
            style.ItemSpacing = ImVec2 {10.0F, 9.0F};
            style.ItemInnerSpacing = ImVec2 {8.0F, 6.0F};
            style.IndentSpacing = 22.0F;
            style.ScrollbarSize = 12.0F;
            style.GrabMinSize = 14.0F;
            style.WindowBorderSize = 0.0F;
            style.ChildBorderSize = 0.0F;
            style.PopupBorderSize = 1.0F;
            style.FrameBorderSize = 1.0F;
            style.WindowRounding = 0.0F;
            style.ChildRounding = 0.0F;
            style.FrameRounding = 3.0F;
            style.PopupRounding = 3.0F;
            style.ScrollbarRounding = 0.0F;
            style.GrabRounding = 2.0F;
            style.TabRounding = 0.0F;
            style.DisabledAlpha = 0.4F;
            style.TreeLinesFlags = ImGuiTreeNodeFlags_DrawLinesToNodes;
            style.TreeLinesSize = 1.0F;
            style.WindowTitleAlign = ImVec2 {0.0F, 0.5F};
            style.SelectableTextAlign = ImVec2 {0.0F, 0.5F};
        }

        void ApplyColors(ImGuiStyle &style)
        {
            auto *const colors {style.Colors};

            colors[ImGuiCol_Text] = ConvertColor(GetColors().ink);
            colors[ImGuiCol_TextDisabled] = ConvertColor(GetColors().mutedInk);
            colors[ImGuiCol_TextLink] = ConvertColor(GetColors().blue);
            colors[ImGuiCol_TextSelectedBg] = ConvertColorWithAlpha(GetColors().pink, 0.28F);
            colors[ImGuiCol_InputTextCursor] = ConvertColor(GetColors().pink);
            colors[ImGuiCol_WindowBg] = ConvertColorWithAlpha(GetColors().paper, 0.0F);
            colors[ImGuiCol_ChildBg] = ConvertColorWithAlpha(GetColors().paper, 0.0F);
            colors[ImGuiCol_PopupBg] = ConvertColor(GetColors().paper);
            colors[ImGuiCol_MenuBarBg] = ConvertColorWithAlpha(GetColors().paper, 0.0F);
            colors[ImGuiCol_Border] = ConvertColor(GetColors().blue);
            colors[ImGuiCol_BorderShadow] = ConvertColorWithAlpha(GetColors().ink, 0.0F);
            colors[ImGuiCol_FrameBg] = ConvertColorWithAlpha(GetColors().paper, 0.0F);
            colors[ImGuiCol_FrameBgHovered] = ConvertColor(GetColors().overprintTint);
            colors[ImGuiCol_FrameBgActive] = ConvertColor(GetColors().pinkTint);
            colors[ImGuiCol_TitleBg] = ConvertColor(GetColors().paper);
            colors[ImGuiCol_TitleBgActive] = ConvertColor(GetColors().paper);
            colors[ImGuiCol_TitleBgCollapsed] = ConvertColor(GetColors().paper);
            colors[ImGuiCol_ScrollbarBg] = ConvertColorWithAlpha(GetColors().paper, 0.0F);
            colors[ImGuiCol_ScrollbarGrab] = ConvertColorWithAlpha(GetColors().blue, 0.35F);
            colors[ImGuiCol_ScrollbarGrabHovered] = ConvertColorWithAlpha(GetColors().blue, 0.7F);
            colors[ImGuiCol_ScrollbarGrabActive] = ConvertColor(GetColors().pink);
            colors[ImGuiCol_CheckMark] = ConvertColor(GetColors().onPink);
            colors[ImGuiCol_CheckboxSelectedBg] = ConvertColor(GetColors().pink);
            colors[ImGuiCol_SliderGrab] = ConvertColor(GetColors().pink);
            colors[ImGuiCol_SliderGrabActive] = ConvertColor(GetColors().overprint);
            colors[ImGuiCol_Button] = ConvertColorWithAlpha(GetColors().paper, 0.0F);
            colors[ImGuiCol_ButtonHovered] = ConvertColor(GetColors().overprintTint);
            colors[ImGuiCol_ButtonActive] = ConvertColor(GetColors().pinkTint);
            colors[ImGuiCol_Header] = ConvertColor(GetColors().pinkTint);
            colors[ImGuiCol_HeaderHovered] = ConvertColor(GetColors().overprintTint);
            colors[ImGuiCol_HeaderActive] = ConvertColor(GetColors().pinkTint);
            colors[ImGuiCol_Separator] = ConvertColor(GetColors().blue);
            colors[ImGuiCol_SeparatorHovered] = ConvertColor(GetColors().pink);
            colors[ImGuiCol_SeparatorActive] = ConvertColor(GetColors().pink);
            colors[ImGuiCol_ResizeGrip] = ConvertColorWithAlpha(GetColors().paper, 0.0F);
            colors[ImGuiCol_ResizeGripHovered] = ConvertColorWithAlpha(GetColors().paper, 0.0F);
            colors[ImGuiCol_ResizeGripActive] = ConvertColorWithAlpha(GetColors().paper, 0.0F);
            colors[ImGuiCol_PlotHistogram] = ConvertColor(GetColors().pink);
            colors[ImGuiCol_PlotHistogramHovered] = ConvertColor(GetColors().overprint);
            colors[ImGuiCol_TableHeaderBg] = ConvertColor(GetColors().blueTint);
            colors[ImGuiCol_TableBorderStrong] = ConvertColor(GetColors().blue);
            colors[ImGuiCol_TableBorderLight] = ConvertColorWithAlpha(GetColors().blue, 0.5F);
            colors[ImGuiCol_TableRowBg] = ConvertColorWithAlpha(GetColors().paper, 0.0F);
            colors[ImGuiCol_TableRowBgAlt] = ConvertColorWithAlpha(GetColors().blue, 0.07F);
            colors[ImGuiCol_TreeLines] = ConvertColorWithAlpha(GetColors().blue, 0.45F);
            colors[ImGuiCol_UnsavedMarker] = ConvertColor(GetColors().pink);
            colors[ImGuiCol_DragDropTarget] = ConvertColor(GetColors().pink);
            colors[ImGuiCol_NavCursor] = ConvertColor(GetColors().pink);
            colors[ImGuiCol_NavWindowingHighlight] = ConvertColor(GetColors().pink);
            colors[ImGuiCol_NavWindowingDimBg] = ConvertColorWithAlpha(GetColors().ink, 0.25F);
            colors[ImGuiCol_ModalWindowDimBg] = ConvertColorWithAlpha(GetColors().paper, 0.55F);
        }
    }

    Theme GetCurrentTheme() noexcept
    {
        return currentTheme;
    }

    const Palette &GetColors() noexcept
    {
        return currentTheme == Theme::dark ? kDarkPalette : kLightPalette;
    }

    const Typefaces &GetFonts() noexcept
    {
        return typefaces;
    }

    std::string_view GetThemeName(const Theme theme) noexcept
    {
        return FindOption(kThemes, theme).name;
    }

    std::expected<Theme, std::string> ParseTheme(const std::string_view name)
    {
        return ParseOption(kThemes, name, "theme");
    }

    void ApplyTheme(const Theme theme)
    {
        LoadFonts();
        ApplyMetrics(ImGui::GetStyle());
        SetTheme(theme);
    }

    void SetTheme(const Theme theme)
    {
        currentTheme = theme;
        ApplyColors(ImGui::GetStyle());
    }

    void DrawPaper(GlTexture &paper)
    {
        auto *const viewport {ImGui::GetMainViewport()};
        auto *const drawList {ImGui::GetBackgroundDrawList()};
        const auto min {viewport->Pos};
        const auto max {ImVec2 {min.x + viewport->Size.x, min.y + viewport->Size.y}};

        if (!paper.GetId())
        {
            const auto image {DecodeImage(assets::GetPaperTexture())};

            if (!image || !paper.Upload(*image, Wrap::mirroredRepeat))
            {
                drawList->AddRectFilled(min, max, GetColors().paper);
                return;
            }
        }

        BeginTextureSampling(drawList);
        drawList->AddImage(ImTextureRef {static_cast<ImTextureID>(paper.GetId())}, min, max, ImVec2 {0.0F, 0.0F}, ImVec2 {viewport->Size.x / kPaperTile, viewport->Size.y / kPaperTile}, GetColors().paperTint);
        EndTextureSampling(drawList);
    }
}
