#include "core/exporter/atlas_export.hpp"
#include "core/exporter/frame_geometry.hpp"

namespace pixelpack
{
    namespace
    {
        constexpr std::string_view kXmlHeader {"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"};

        [[nodiscard]] bool IsOnSheet(const AtlasExport &input, const std::size_t idx, const std::size_t sheet) noexcept
        {
            return input.layout.placements[idx].sheet == sheet;
        }

        [[nodiscard]] std::string EscapeXml(const std::string_view text)
        {
            std::string escaped {};

            for (const auto character : text)
            {
                switch (character)
                {
                case '&': escaped += "&amp;"; break;
                case '<': escaped += "&lt;"; break;
                case '>': escaped += "&gt;"; break;
                case '"': escaped += "&quot;"; break;
                default: escaped += character; break;
                }
            }

            return escaped;
        }

        [[nodiscard]] std::string MakeSubTexture(const AtlasExport &input, const std::size_t idx)
        {
            const auto &sprite {input.sprites[idx]};
            const auto &rect {input.layout.placements[idx].rect};
            const auto geometry {ComputeFrameGeometry(sprite, input.trim)};
            const auto isWhole {geometry.offset == Point {} && geometry.source.w == sprite.image.w && geometry.source.h == sprite.image.h};
            auto text {std::format("  <SubTexture name=\"{}\" x=\"{}\" y=\"{}\" width=\"{}\" height=\"{}\"", EscapeXml(sprite.name), rect.x, rect.y, sprite.image.w, sprite.image.h)};

            if (!isWhole)
            {
                text += std::format(" frameX=\"{}\" frameY=\"{}\" frameWidth=\"{}\" frameHeight=\"{}\"", -geometry.offset.x, -geometry.offset.y, geometry.source.w, geometry.source.h);
            }

            return text + "/>\n";
        }

        [[nodiscard]] std::string FormatHalf(const int doubled)
        {
            return std::format("{}", doubled / 2.0);
        }

        [[nodiscard]] std::string MakeKey(const std::string_view key, const std::string_view value, const std::string_view indent)
        {
            return std::format("{}<key>{}</key>\n{}{}\n", indent, key, indent, value);
        }

        [[nodiscard]] std::string MakeString(const std::string_view text)
        {
            return std::format("<string>{}</string>", text);
        }

        [[nodiscard]] std::string MakeCocosFrame(const AtlasExport &input, const std::size_t idx)
        {
            constexpr std::string_view kIndent {"            "};
            const auto &sprite {input.sprites[idx]};
            const auto &placement {input.layout.placements[idx]};
            const auto geometry {ComputeFrameGeometry(sprite, input.trim)};
            const auto &source {geometry.source};
            const auto offsetX {FormatHalf(2 * geometry.offset.x + sprite.image.w - source.w)};
            const auto offsetY {FormatHalf(source.h - sprite.image.h - 2 * geometry.offset.y)};
            auto text {std::format("        <key>{}</key>\n        <dict>\n", EscapeXml(sprite.name))};

            text += MakeKey("aliases", "<array/>", kIndent);
            text += MakeKey("spriteOffset", MakeString(std::format("{{{},{}}}", offsetX, offsetY)), kIndent);
            text += MakeKey("spriteSize", MakeString(std::format("{{{},{}}}", sprite.image.w, sprite.image.h)), kIndent);
            text += MakeKey("spriteSourceSize", MakeString(std::format("{{{},{}}}", source.w, source.h)), kIndent);
            text += MakeKey("textureRect", MakeString(std::format("{{{{{},{}}},{{{},{}}}}}", placement.rect.x, placement.rect.y, sprite.image.w, sprite.image.h)), kIndent);
            text += MakeKey("textureRotated", placement.isRotated ? "<true/>" : "<false/>", kIndent);
            return text + "        </dict>\n";
        }
    }

    std::string ExportSparrowXml(const AtlasExport &input, const std::size_t sheet)
    {
        auto text {std::format("{}<TextureAtlas imagePath=\"{}\">\n", kXmlHeader, EscapeXml(input.imageNames[sheet]))};

        for (std::size_t idx {0}; idx < input.sprites.size(); ++idx)
        {
            text += IsOnSheet(input, idx, sheet) ? MakeSubTexture(input, idx) : "";
        }

        return text + "</TextureAtlas>\n";
    }

    std::string ExportCocosPlist(const AtlasExport &input, const std::size_t sheet)
    {
        constexpr std::string_view kIndent {"        "};
        const auto &size {input.layout.sheets[sheet]};
        const auto image {MakeString(EscapeXml(input.imageNames[sheet]))};
        auto text {std::format("{}<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n<plist version=\"1.0\">\n    <dict>\n        <key>frames</key>\n        <dict>\n", kXmlHeader)};

        for (std::size_t idx {0}; idx < input.sprites.size(); ++idx)
        {
            text += IsOnSheet(input, idx, sheet) ? MakeCocosFrame(input, idx) : "";
        }

        text += "        </dict>\n        <key>metadata</key>\n        <dict>\n";
        text += MakeKey("format", "<integer>3</integer>", kIndent);
        text += MakeKey("pixelFormat", MakeString(GetPixelFormatLabel(input.pixel)), kIndent);
        text += MakeKey("premultiplyAlpha", input.isPremultiplied ? "<true/>" : "<false/>", kIndent);
        text += MakeKey("realTextureFileName", image, kIndent);
        text += MakeKey("size", MakeString(std::format("{{{},{}}}", size.w, size.h)), kIndent);
        text += MakeKey("textureFileName", image, kIndent);
        return text + "        </dict>\n    </dict>\n</plist>\n";
    }
}
