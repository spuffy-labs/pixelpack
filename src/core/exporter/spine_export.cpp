#include "core/exporter/atlas_export.hpp"
#include "core/exporter/frame_geometry.hpp"
#include "core/utf8.hpp"
#include <utility>

namespace pixelpack
{
    namespace
    {
        [[nodiscard]] std::string_view GetSpinePixelFormat(const PixelFormat pixel)
        {
            switch (pixel)
            {
            case PixelFormat::rgba4444: return "RGBA4444";
            case PixelFormat::rgb888: return "RGB888";
            case PixelFormat::rgb565: return "RGB565";
            case PixelFormat::grayAlpha: return "LuminanceAlpha";
            case PixelFormat::gray: return "Intensity";
            case PixelFormat::alpha: return "Alpha";
            case PixelFormat::rgba8888: return "RGBA8888";
            case PixelFormat::rgba5551: return "RGBA8888";
            }

            std::unreachable();
        }

        [[nodiscard]] std::string FormatInsets(const int first, const int second, const int third, const int fourth)
        {
            return std::format("{}, {}, {}, {}", first, second, third, fourth);
        }

        void AppendSlice(std::string &text, const NineSlice &slice)
        {
            const auto &borders {slice.borders};
            const auto &padding {slice.padding};

            text += std::format("  split: {}\n", FormatInsets(borders.left, borders.right, borders.top, borders.bottom));

            if (padding != Insets {})
            {
                text += std::format("  pad: {}\n", FormatInsets(padding.left, padding.right, padding.top, padding.bottom));
            }
        }

        void AppendRegion(std::string &text, const AtlasExport &input, const std::size_t idx)
        {
            const auto &sprite {input.sprites[idx]};
            const auto &placement {input.layout.placements[idx]};
            const auto geometry {ComputeFrameGeometry(sprite, input.trim)};
            const auto &offset {geometry.offset};
            const auto isWhole {offset == Point {} && geometry.source.w == sprite.image.w && geometry.source.h == sprite.image.h};

            text += std::format("{}\n", ConvertToGenericUtf8(ConvertFromUtf8(sprite.name).replace_extension()));
            text += std::format("  bounds: {}\n", FormatInsets(placement.rect.x, placement.rect.y, sprite.image.w, sprite.image.h));

            if (!isWhole)
            {
                text += std::format("  offsets: {}\n", FormatInsets(offset.x, geometry.source.h - sprite.image.h - offset.y, geometry.source.w, geometry.source.h));
            }

            if (placement.isRotated)
            {
                text += "  rotate: 90\n";
            }

            if (sprite.slice)
            {
                AppendSlice(text, *sprite.slice);
            }
        }

        void AppendPage(std::string &text, const AtlasExport &input, const std::size_t sheet)
        {
            const auto &size {input.layout.sheets[sheet]};

            text += std::format("{}\nsize: {}, {}\nformat: {}\nfilter: Linear, Linear\nrepeat: none\n", input.imageNames[sheet], size.w, size.h, GetSpinePixelFormat(input.pixel));
            text += input.isPremultiplied ? "pma: true\n" : "";

            for (std::size_t idx {0}; idx < input.sprites.size(); ++idx)
            {
                if (input.layout.placements[idx].sheet == sheet)
                {
                    AppendRegion(text, input, idx);
                }
            }
        }
    }

    std::string ExportSpineAtlas(const AtlasExport &input)
    {
        std::string text {};

        for (std::size_t sheet {0}; sheet < input.layout.sheets.size(); ++sheet)
        {
            text += sheet > 0 ? "\n" : "";
            AppendPage(text, input, sheet);
        }

        return text;
    }
}
