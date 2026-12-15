#include "gui/panels/sprite_outlines.hpp"
#include "gui/widgets/theme.hpp"
#include <algorithm>
#include <cmath>

namespace pixelpack::gui
{
    namespace
    {
        constexpr std::size_t kMinDiagonalVertices {4};
        constexpr auto kOutlineAlpha {0.75F};
        constexpr auto kTagPadding {ImVec2 {7.0F, 4.0F}};
        constexpr auto kTagOffset {2.0F};
        constexpr auto kMinPlaceholderHit {8.0F};

        [[nodiscard]] bool IsOnSheet(const BuiltAtlas &built, const std::size_t idx, const std::size_t sheet) noexcept
        {
            return built.layout.placements[idx].sheet == sheet
                && built.links[idx].master == idx
                && !built.sprites[idx].isPlaceholder;
        }

        [[nodiscard]] bool IsOnPlaceholder(const Rect &block, const ImVec2 point, const float zoom) noexcept
        {
            const auto half {std::max(static_cast<float>(block.w), kMinPlaceholderHit / zoom) / 2.0F};
            const auto centerX {static_cast<float>(block.x) + static_cast<float>(block.w) / 2.0F};
            const auto centerY {static_cast<float>(block.y) + static_cast<float>(block.h) / 2.0F};
            return std::abs(point.x - centerX) <= half && std::abs(point.y - centerY) <= half;
        }

        [[nodiscard]] Rect MakePlaceholderBlock(const Rect &pixel) noexcept
        {
            return {.x = pixel.x - kPlaceholderBorder, .y = pixel.y - kPlaceholderBorder, .w = pixel.w + 2 * kPlaceholderBorder, .h = pixel.h + 2 * kPlaceholderBorder};
        }

        [[nodiscard]] std::string FormatPlaceholderTag(const BuiltAtlas &built)
        {
            const auto count {std::ranges::count_if(built.sprites, &Sprite::isPlaceholder)};
            const auto *const pronoun {count == 1 ? "it" : "them"};
            return std::format("Magenta placeholder of {} disabled sprite{}\nThe game draws {} from this pixel. Enable {} in the Sprites view", count, count == 1 ? "" : "s", pronoun, pronoun);
        }

        [[nodiscard]] std::string FormatSpriteTag(const Sprite &sprite)
        {
            if (sprite.scale == 1.0)
            {
                return std::format("{}  {}\u00d7{}", sprite.name, sprite.sourceW, sprite.sourceH);
            }

            return std::format("{}  {}\u00d7{}  \u00b7  \u00d7{:g}", sprite.name, sprite.sourceW, sprite.sourceH, sprite.scale);
        }

        [[nodiscard]] std::optional<std::size_t> FindPlaceholder(const BuiltAtlas &built, const std::size_t sheet) noexcept
        {
            for (std::size_t idx {0}; idx < built.sprites.size(); ++idx)
            {
                if (built.sprites[idx].isPlaceholder && built.layout.placements[idx].sheet == sheet)
                {
                    return idx;
                }
            }

            return std::nullopt;
        }

        void DrawOutline(const BuiltAtlas &built, const std::size_t idx, const float zoom, ImDrawList *const drawList, const ImVec2 origin, const ImU32 color, const float thickness)
        {
            const auto &placement {built.layout.placements[idx]};
            const auto &sprite {built.sprites[idx]};
            const auto rect {sprite.isPlaceholder ? MakePlaceholderBlock(placement.rect) : placement.rect};
            const auto ToScreen = [&origin, zoom](const int x, const int y)
            {
                return ImVec2 {origin.x + static_cast<float>(x) * zoom, origin.y + static_cast<float>(y) * zoom};
            };

            if (sprite.hull.empty())
            {
                const auto topLeft {ToScreen(rect.x, rect.y)};
                const auto bottomRight {ToScreen(rect.x + rect.w, rect.y + rect.h)};
                drawList->AddRect(topLeft, bottomRight, color, 0.0F, ImDrawFlags_None, thickness);
                drawList->AddLine(topLeft, bottomRight, color, thickness);
                return;
            }

            const auto ToHullScreen = [&sprite, &placement, &rect, &ToScreen](const std::size_t vertex)
            {
                const auto &point {sprite.hull[vertex % sprite.hull.size()]};
                const auto mapped {placement.isRotated ? MapPoint(kQuarterTurn, point, sprite.image.w, sprite.image.h, 0) : point};
                return ToScreen(rect.x + mapped.x, rect.y + mapped.y);
            };

            for (std::size_t vertex {0}; vertex < sprite.hull.size(); ++vertex)
            {
                drawList->AddLine(ToHullScreen(vertex), ToHullScreen(vertex + 1), color, thickness);
            }

            if (sprite.hull.size() >= kMinDiagonalVertices)
            {
                drawList->AddLine(ToHullScreen(0), ToHullScreen(sprite.hull.size() / 2), color, thickness);
            }
        }
    }

    std::optional<std::size_t> FindSpriteAt(const BuiltAtlas &built, const std::size_t sheet, const ImVec2 point, const float zoom)
    {
        if (const auto placeholder {FindPlaceholder(built, sheet)}; placeholder && IsOnPlaceholder(MakePlaceholderBlock(built.layout.placements[*placeholder].rect), point, zoom))
        {
            return placeholder;
        }

        for (std::size_t idx {0}; idx < built.sprites.size(); ++idx)
        {
            const auto &rect {built.layout.placements[idx].rect};
            const auto isInside {point.x >= static_cast<float>(rect.x) && point.y >= static_cast<float>(rect.y) && point.x < static_cast<float>(rect.x + rect.w) && point.y < static_cast<float>(rect.y + rect.h)};

            if (isInside && IsOnSheet(built, idx, sheet))
            {
                return idx;
            }
        }

        return std::nullopt;
    }

    void DrawOutlines(const BuiltAtlas &built, const std::size_t sheet, const float zoom, ImDrawList *const drawList, const ImVec2 origin)
    {
        const auto color {ImGui::GetColorU32(GetColors().blue, kOutlineAlpha)};

        for (std::size_t idx {0}; idx < built.sprites.size(); ++idx)
        {
            if (IsOnSheet(built, idx, sheet))
            {
                DrawOutline(built, idx, zoom, drawList, origin, color, 1.0F);
            }
        }
    }

    void DrawSpriteTag(const BuiltAtlas &built, const std::size_t idx, const float zoom, const ImVec2 origin)
    {
        auto *const drawList {ImGui::GetForegroundDrawList()};
        const auto &sprite {built.sprites[idx]};
        const auto rect {sprite.isPlaceholder ? MakePlaceholderBlock(built.layout.placements[idx].rect) : built.layout.placements[idx].rect};
        const auto text {sprite.isPlaceholder ? FormatPlaceholderTag(built) : FormatSpriteTag(sprite)};

        DrawOutline(built, idx, zoom, drawList, origin, ImGui::GetColorU32(GetColors().pink), 2.0F);
        ImGui::PushFont(GetFonts().strong, kSmallTextSize);

        const auto textSize {ImGui::CalcTextSize(text.c_str())};
        const auto viewport {ImGui::GetMainViewport()};
        const auto anchor {ImVec2 {origin.x + static_cast<float>(rect.x) * zoom, origin.y + static_cast<float>(rect.y + rect.h) * zoom + kTagOffset}};
        const auto x {std::min(anchor.x, viewport->Pos.x + viewport->Size.x - textSize.x - 2.0F * kTagPadding.x)};
        const auto tagMin {ImVec2 {x, anchor.y}};
        const auto tagMax {ImVec2 {x + textSize.x + 2.0F * kTagPadding.x, anchor.y + textSize.y + 2.0F * kTagPadding.y}};

        drawList->AddRectFilled(tagMin, tagMax, ImGui::GetColorU32(GetColors().pinkInk), 3.0F);
        drawList->AddText(ImVec2 {tagMin.x + kTagPadding.x, tagMin.y + kTagPadding.y}, ImGui::GetColorU32(GetColors().onPink), text.c_str());
        ImGui::PopFont();
    }
}
