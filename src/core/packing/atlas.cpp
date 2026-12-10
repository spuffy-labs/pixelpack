#include "core/packing/atlas.hpp"
#include "core/packing/shape.hpp"
#include <optional>

namespace pixelpack
{
    namespace
    {
        [[nodiscard]] Transform MakeRotation(const ComposeSettings &settings) noexcept
        {
            return {.turns = settings.rotationTurns, .isFlipped = false};
        }

        [[nodiscard]] std::optional<std::string> FindPlacementError(const std::string &name, const Image &stored, const Rect &rect, const Image &atlas, const int extrude)
        {
            if (stored.w != rect.w || stored.h != rect.h)
            {
                return std::format("sprite {} does not match its placement size", name);
            }

            if (rect.x - extrude < 0 || rect.y - extrude < 0 || rect.x + rect.w + extrude > atlas.w || rect.y + rect.h + extrude > atlas.h)
            {
                return std::format("sprite {} does not fit in its sheet", name);
            }

            return std::nullopt;
        }

        [[nodiscard]] std::vector<Extent> ComputeSpans(const Sprite &sprite, const bool isRotated, const ComposeSettings &settings, const Size &item)
        {
            if (!settings.isMasked || sprite.hull.empty())
            {
                return std::vector<Extent>(static_cast<std::size_t>(item.h), Extent {.start = 0, .end = item.w});
            }

            auto hull {InflateHull(sprite.hull, settings.extrude)};
            const Size unrotated {.w = isRotated ? item.h : item.w, .h = isRotated ? item.w : item.h};

            for (auto &point : hull)
            {
                point = {.x = point.x + settings.extrude, .y = point.y + settings.extrude};
                point = isRotated ? MapPoint(MakeRotation(settings), point, unrotated.w, unrotated.h, 0) : point;
            }

            return ComputeRowExtents(hull, item.h);
        }

        void CopyItem(const Image &stored, const std::vector<Extent> &spans, const Rect &placement, const int extrude, Image &atlas)
        {
            for (int row {0}; row < stored.h + 2 * extrude; ++row)
            {
                const auto &span {spans[static_cast<std::size_t>(row)]};
                const auto sourceY {std::clamp(row - extrude, 0, stored.h - 1)};

                for (int x {std::max(0, span.start)}; x < std::min(stored.w + 2 * extrude, span.end); ++x)
                {
                    const auto sourceX {std::clamp(x - extrude, 0, stored.w - 1)};
                    const auto *const source {stored.pixels.data() + ComputePixelOffset(stored.w, sourceX, sourceY)};

                    std::copy_n(source, kChannelCount, atlas.pixels.data() + ComputePixelOffset(atlas.w, placement.x - extrude + x, placement.y - extrude + row));
                }
            }
        }
    }

    std::expected<std::vector<Image>, std::string> ComposeAtlas(const std::span<const Sprite> sprites, const std::span<const SpriteLink> links, const PackResult &result, const ComposeSettings &settings)
    {
        if (sprites.size() != result.placements.size() || sprites.size() != links.size())
        {
            return std::unexpected("sprite count does not match placement count");
        }

        std::vector<Image> atlases {};

        for (const auto &sheet : result.sheets)
        {
            atlases.push_back({.w = sheet.w, .h = sheet.h, .pixels = std::vector<std::uint8_t>(ComputePixelOffset(sheet.w, 0, sheet.h), 0)});
        }

        for (std::size_t idx {0}; idx < sprites.size(); ++idx)
        {
            const auto &placement {result.placements[idx]};

            if (links[idx].master != idx)
            {
                continue;
            }

            if (placement.sheet >= atlases.size())
            {
                return std::unexpected(std::format("sprite {} is placed on a missing sheet", sprites[idx].name));
            }

            const auto stored {placement.isRotated ? ApplyTransform(sprites[idx].image, MakeRotation(settings)) : sprites[idx].image};
            auto &atlas {atlases[placement.sheet]};
            const auto &rect {placement.rect};
            const auto extrude {settings.extrude};

            if (const auto error {FindPlacementError(sprites[idx].name, stored, rect, atlas, extrude)})
            {
                return std::unexpected(*error);
            }

            CopyItem(stored, ComputeSpans(sprites[idx], placement.isRotated, settings, {.w = stored.w + 2 * extrude, .h = stored.h + 2 * extrude}), rect, extrude, atlas);
        }

        return atlases;
    }
}
