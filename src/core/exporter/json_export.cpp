#include "core/exporter/json_export.hpp"
#include "core/exporter/frame_geometry.hpp"
#include "core/image/scale.hpp"
#include "core/version.hpp"
#include <nlohmann/json.hpp>

namespace pixelpack
{
    namespace
    {
        constexpr auto kDegreesPerTurn {90};
        constexpr auto kJsonIndent {2};

        using Json = nlohmann::ordered_json;

        [[nodiscard]] Json MakeSize(const int w, const int h)
        {
            return {{"w", w}, {"h", h}};
        }

        [[nodiscard]] Json MakePoint(const Point &point)
        {
            return Json::array({point.x, point.y});
        }

        [[nodiscard]] Json MakeStack(const std::string_view master, const Transform &transform)
        {
            const auto isFlippedY {transform.isFlipped && transform.turns == 2};
            const auto isFlippedX {transform.isFlipped && !isFlippedY};

            Json stack {};
            stack["of"] = std::string {master};
            stack["flipX"] = isFlippedX;
            stack["flipY"] = isFlippedY;
            stack["rotation"] = isFlippedY ? 0 : transform.turns * kDegreesPerTurn;
            return stack;
        }

        [[nodiscard]] Json MakeInsets(const Insets &insets)
        {
            return {{"left", insets.left}, {"top", insets.top}, {"right", insets.right}, {"bottom", insets.bottom}};
        }

        [[nodiscard]] Json MakeNineSlice(const NineSlice &slice, const Size &size)
        {
            Json body {};
            body["borders"] = MakeInsets(slice.borders);
            body["size"] = MakeSize(size.w, size.h);
            body["fill"] = {{"x", std::string {GetSliceFillName(slice.fillX)}}, {"y", std::string {GetSliceFillName(slice.fillY)}}};

            if (slice.padding != Insets {})
            {
                body["padding"] = MakeInsets(slice.padding);
            }

            return body;
        }

        [[nodiscard]] Json MakeMeta(const SheetExport &input)
        {
            const auto &sheet {input.layout.sheets[input.sheet]};

            Json meta {};
            meta["app"] = "PixelPack";
            meta["version"] = std::string(GetVersion());
            meta["image"] = std::string(input.imageName);
            meta["format"] = std::string(input.pixelFormat);
            meta["size"] = MakeSize(sheet.w, sheet.h);
            meta["scale"] = std::format("{}", input.scalePercent / 100.0);
            return meta;
        }

        void AddScale9Borders(Json &body, const Sprite &sprite)
        {
            if (!sprite.slice)
            {
                return;
            }

            const auto &borders {sprite.slice->borders};
            body["scale9Borders"] = {{"x", borders.left}, {"y", borders.top}, {"w", sprite.image.w - borders.left - borders.right}, {"h", sprite.image.h - borders.top - borders.bottom}};
        }

        void AddMesh(Json &body, const Sprite &master, const Placement &placement, const Transform &transform, const Point &origin)
        {
            Json vertices = Json::array();
            Json uvs = Json::array();
            Json triangles = Json::array();

            for (const auto &point : master.hull)
            {
                const auto stored {placement.isRotated ? MapPoint(kQuarterTurn, point, master.image.w, master.image.h, 0) : point};

                const auto mapped {MapPoint(transform, point, master.image.w, master.image.h, 0)};

                vertices.push_back(MakePoint({.x = mapped.x + origin.x, .y = mapped.y + origin.y}));
                uvs.push_back(MakePoint({.x = placement.rect.x + stored.x, .y = placement.rect.y + stored.y}));
            }

            for (int idx {1}; idx + 1 < static_cast<int>(master.hull.size()); ++idx)
            {
                triangles.push_back(Json::array({0, idx, idx + 1}));
            }

            body["vertices"] = std::move(vertices);
            body["verticesUV"] = std::move(uvs);
            body["triangles"] = std::move(triangles);
        }

        [[nodiscard]] Json MakeFrameBody(const SheetExport &input, const std::size_t idx)
        {
            const auto &sprite {input.sprites[idx]};
            const auto &link {input.links[idx]};
            const auto &master {input.sprites[link.master]};
            const auto &placement {input.layout.placements[idx]};
            const auto &rect {placement.rect};
            const auto geometry {ComputeFrameGeometry(sprite, input.trim)};
            const auto &offset {geometry.offset};
            const auto drawn {sprite.isPlaceholder ? geometry.source : Size {.w = sprite.image.w, .h = sprite.image.h}};

            Json body {};
            body["frame"] = {{"x", rect.x}, {"y", rect.y}, {"w", rect.w}, {"h", rect.h}};
            body["rotated"] = placement.isRotated;
            body["trimmed"] = geometry.isTrimmed;
            body["spriteSourceSize"] = {{"x", offset.x}, {"y", offset.y}, {"w", drawn.w}, {"h", drawn.h}};
            body["sourceSize"] = MakeSize(geometry.source.w, geometry.source.h);

            if (input.isStrict)
            {
                AddScale9Borders(body, sprite);
                return body;
            }

            if (sprite.scale != 1.0)
            {
                body["scale"] = sprite.scale;
            }

            if (sprite.isPlaceholder)
            {
                body["placeholder"] = true;
            }

            if (sprite.slice)
            {
                const Size size {.w = ComputeScaledLength(sprite.fileW, input.scalePercent, sprite.scale), .h = ComputeScaledLength(sprite.fileH, input.scalePercent, sprite.scale)};
                body["nineSlice"] = MakeNineSlice(*sprite.slice, size);
            }
            else if (!master.hull.empty())
            {
                AddMesh(body, master, placement, link.transform, offset);
            }

            if (link.master != idx)
            {
                body["stack"] = MakeStack(master.name, link.transform);
            }

            return body;
        }
    }

    std::string ExportJson(const SheetExport &input)
    {
        const auto isArray {input.jsonLayout == JsonLayout::array};
        auto frames = isArray ? Json::array() : Json::object();

        for (std::size_t idx {0}; idx < input.sprites.size(); ++idx)
        {
            if (input.layout.placements[idx].sheet != input.sheet)
            {
                continue;
            }

            auto body = MakeFrameBody(input, idx);

            if (!isArray)
            {
                frames[input.sprites[idx].name] = std::move(body);
                continue;
            }

            Json frame {};
            frame["filename"] = input.sprites[idx].name;
            frame.update(body);
            frames.push_back(std::move(frame));
        }

        Json document {};
        document["frames"] = std::move(frames);
        document["meta"] = MakeMeta(input);
        return document.dump(kJsonIndent) + '\n';
    }

    std::string_view GetJsonLayoutName(const JsonLayout layout) noexcept
    {
        return FindOption(kJsonLayouts, layout).name;
    }

    std::expected<JsonLayout, std::string> ParseJsonLayout(const std::string_view name)
    {
        return ParseOption(kJsonLayouts, name, "format");
    }
}
