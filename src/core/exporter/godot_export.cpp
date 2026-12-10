#include "core/exporter/atlas_export.hpp"
#include "core/exporter/frame_geometry.hpp"
#include "core/utf8.hpp"
#include <utility>

namespace pixelpack
{
    namespace
    {
        constexpr std::string_view kResourceExtension {".tres"};

        [[nodiscard]] int GetAxisStretch(const SliceFill fill) noexcept
        {
            switch (fill)
            {
            case SliceFill::tile: return 1;
            case SliceFill::tileFit: return 2;
            case SliceFill::stretch: return 0;
            }

            std::unreachable();
        }

        [[nodiscard]] std::string FormatRect(const int x, const int y, const int w, const int h)
        {
            return std::format("Rect2({}, {}, {}, {})", x, y, w, h);
        }

        [[nodiscard]] std::string MakeHeader(const std::string_view type, const std::filesystem::path &file, const std::string &imageName)
        {
            const auto image {ConvertToGenericUtf8(ConvertFromUtf8(imageName).lexically_relative(file.parent_path()))};
            return std::format("[gd_resource type=\"{}\" format=3]\n\n[ext_resource type=\"Texture2D\" path=\"{}\" id=\"1_atlas\"]\n\n[resource]\n", type, image);
        }

        [[nodiscard]] std::string MakeAtlasTexture(const Sprite &sprite, const Rect &rect, const TrimMode trim)
        {
            const auto geometry {ComputeFrameGeometry(sprite, trim)};
            const auto &offset {geometry.offset};
            const auto isWhole {offset == Point {} && geometry.source.w == sprite.image.w && geometry.source.h == sprite.image.h};
            auto text {std::format("atlas = ExtResource(\"1_atlas\")\nregion = {}\n", FormatRect(rect.x, rect.y, sprite.image.w, sprite.image.h))};

            if (!isWhole)
            {
                text += std::format("margin = {}\n", FormatRect(offset.x, offset.y, geometry.source.w - sprite.image.w, geometry.source.h - sprite.image.h));
            }

            return text;
        }

        void AppendSides(std::string &text, const std::string_view prefix, const Insets &insets)
        {
            text += std::format("{}_left = {}.0\n{}_top = {}.0\n{}_right = {}.0\n{}_bottom = {}.0\n", prefix, insets.left, prefix, insets.top, prefix, insets.right, prefix, insets.bottom);
        }

        void AppendStretch(std::string &text, const std::string_view axis, const SliceFill fill)
        {
            const auto mode {GetAxisStretch(fill)};
            text += mode != 0 ? std::format("axis_stretch_{} = {}\n", axis, mode) : "";
        }

        [[nodiscard]] std::string MakeStyleBox(const Sprite &sprite, const Rect &rect, const NineSlice &slice)
        {
            std::string text {"texture = ExtResource(\"1_atlas\")\n"};

            AppendSides(text, "texture_margin", slice.borders);
            AppendStretch(text, "horizontal", slice.fillX);
            AppendStretch(text, "vertical", slice.fillY);
            text += std::format("region_rect = {}\n", FormatRect(rect.x, rect.y, sprite.image.w, sprite.image.h));

            if (slice.padding != Insets {})
            {
                AppendSides(text, "content_margin", slice.padding);
            }

            return text;
        }
    }

    std::vector<ResourceFile> ExportGodotResources(const AtlasExport &input)
    {
        std::vector<ResourceFile> files {};

        for (std::size_t idx {0}; idx < input.sprites.size(); ++idx)
        {
            const auto &sprite {input.sprites[idx]};
            const auto &placement {input.layout.placements[idx]};
            const auto &imageName {input.imageNames[placement.sheet]};
            const auto path {ConvertFromUtf8(sprite.name).replace_extension(kResourceExtension)};
            const auto file {ConvertFromUtf8(input.dataName) / path};
            const auto header {MakeHeader(sprite.slice ? "StyleBoxTexture" : "AtlasTexture", file, imageName)};

            files.push_back({.path = path, .text = header + (sprite.slice ? MakeStyleBox(sprite, placement.rect, *sprite.slice) : MakeAtlasTexture(sprite, placement.rect, input.trim))});
        }

        return files;
    }
}
