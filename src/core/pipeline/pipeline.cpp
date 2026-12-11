#include "core/pipeline/pipeline.hpp"
#include "core/packing/atlas.hpp"
#include "core/packing/shape.hpp"
#include "core/pipeline/image_files.hpp"
#include "core/utf8.hpp"

namespace pixelpack
{
    namespace
    {
        struct PackInput
        {
            std::vector<std::size_t> packedIdx {};
            std::vector<Size> sizes {};
            std::vector<bool> upright {};
            std::vector<std::vector<Point>> hulls {};
        };

        [[nodiscard]] PackResult MakeLayout(const PackResult &packed, const std::vector<std::size_t> &packedIdx, const std::vector<SpriteLink> &links, const int extrude)
        {
            PackResult layout {.sheets = packed.sheets, .placements = std::vector<Placement>(links.size())};

            for (std::size_t idx {0}; idx < packedIdx.size(); ++idx)
            {
                auto placement {packed.placements[idx]};

                placement.rect = {.x = placement.rect.x + extrude, .y = placement.rect.y + extrude, .w = placement.rect.w - 2 * extrude, .h = placement.rect.h - 2 * extrude};
                layout.placements[packedIdx[idx]] = placement;
            }

            for (std::size_t idx {0}; idx < links.size(); ++idx)
            {
                layout.placements[idx] = layout.placements[links[idx].master];
            }

            return layout;
        }

        [[nodiscard]] std::expected<void, std::string> ValidateSmartFolders(const std::vector<std::filesystem::path> &smartFolders)
        {
            if (smartFolders.empty())
            {
                return std::unexpected("no smart folder specified");
            }

            for (const auto &folder : smartFolders)
            {
                if (!std::filesystem::is_directory(folder))
                {
                    return std::unexpected("smart folder is not a directory: " + ConvertToUtf8(folder));
                }
            }

            return {};
        }

        [[nodiscard]] std::expected<void, std::string> ValidateSettings(const ProjectSettings &settings)
        {
            if (const auto valid {ValidateTexture(settings.texture)}; !valid)
            {
                return std::unexpected(valid.error());
            }

            if (settings.scale < kMinScale || settings.scale > kMaxScale)
            {
                return std::unexpected(std::format("scale must be between {} and {} percent", kMinScale, kMaxScale));
            }

            if (const auto valid {ValidateTrim(settings.trim)}; !valid)
            {
                return std::unexpected(valid.error());
            }

            if (settings.extrude < 0 || settings.extrude > kMaxExtrude)
            {
                return std::unexpected(std::format("extrude must be between 0 and {}", kMaxExtrude));
            }

            for (const auto &[target, scale] : settings.spriteScales)
            {
                if (const auto valid {ValidateSpriteScale(scale)}; !valid)
                {
                    return std::unexpected(std::format("{}: {}", ConvertToUtf8(target), valid.error()));
                }
            }

            for (const auto &[target, slice] : settings.spriteSlices)
            {
                if (!slice)
                {
                    continue;
                }

                if (const auto valid {ValidateNineSlice(*slice)}; !valid)
                {
                    return std::unexpected(std::format("{}: {}", ConvertToUtf8(target), valid.error()));
                }
            }

            return {};
        }

        [[nodiscard]] std::vector<Point> MakePackHull(const std::vector<Point> &spriteHull, const int extrude)
        {
            const auto Shift = [extrude](const Point &point)
            {
                return Point {.x = point.x + extrude, .y = point.y + extrude};
            };

            auto hull {InflateHull(spriteHull, extrude)};
            std::ranges::transform(hull, hull.begin(), Shift);
            return hull;
        }

        [[nodiscard]] PackInput PreparePackInput(std::vector<Sprite> &sprites, const std::vector<SpriteLink> &links, const ProjectSettings &settings)
        {
            const auto isPolygonTrim {GetEffectiveTrimMode(settings) == TrimMode::polygon};
            const auto canRotateSlices {GetFormatSupport(settings.dataFormat).canRotateSlices};
            const auto extrude {settings.extrude};
            PackInput input {};

            for (std::size_t idx {0}; idx < sprites.size(); ++idx)
            {
                if (links[idx].master != idx)
                {
                    continue;
                }

                auto &sprite {sprites[idx]};

                input.packedIdx.push_back(idx);
                input.sizes.push_back({.w = sprite.image.w + 2 * extrude, .h = sprite.image.h + 2 * extrude});
                input.upright.push_back(sprite.slice && !canRotateSlices);

                if (isPolygonTrim && sprite.slice)
                {
                    sprite.hull = {{.x = 0, .y = 0}, {.x = sprite.image.w, .y = 0}, {.x = sprite.image.w, .y = sprite.image.h}, {.x = 0, .y = sprite.image.h}};
                }
                else if (isPolygonTrim)
                {
                    sprite.hull = ClampHull(InflateHull(ComputeConvexHull(sprite.image, settings.trim.threshold), settings.trim.margin), sprite.image.w, sprite.image.h);
                }

                if (settings.pack.method == PlacingMethod::polygon)
                {
                    input.hulls.push_back(MakePackHull(sprite.hull, extrude));
                }
            }

            return input;
        }

        void ApplyNineSlice(Sprite &sprite, const Image &scaled, const NineSlice &slice)
        {
            const auto scaledSlice {ScaleNineSlice(slice, sprite.fileW, sprite.fileH, scaled.w, scaled.h)};

            sprite.image = CompressNineSlice(scaled, scaledSlice);
            sprite.sourceW = sprite.image.w;
            sprite.sourceH = sprite.image.h;
            sprite.slice = scaledSlice;
        }

        [[nodiscard]] std::expected<Sprite, std::string> LoadSprite(const ImageFile &file, const ProjectSettings &settings, ImageCache &cache)
        {
            auto image {cache.Read(file)};

            if (!image)
            {
                return std::unexpected(image.error());
            }

            const auto rule {FindSpriteRule(settings.spriteScales, file.path)};
            const auto spriteScale {rule == settings.spriteScales.end() ? 1.0 : rule->second};
            const auto fileW {image->w};
            const auto fileH {image->h};
            const auto slice {FindNineSlice(settings.spriteSlices, file.path)};

            if (const auto valid {slice ? ValidateNineSlice(*slice, fileW, fileH) : std::expected<void, std::string> {}}; !valid)
            {
                return std::unexpected(std::format("{}: {}", ConvertToUtf8(file.path), valid.error()));
            }

            const auto isUnscaled {settings.scale == kMaxScale && spriteScale == 1.0};
            auto scaled {isUnscaled ? std::move(*image) : ScaleImage(*image, settings.scale, settings.scaleMode, spriteScale)};

            ApplyTransparency(scaled, settings.texture.transparency);

            Sprite sprite {.fileW = fileW, .fileH = fileH, .sourceW = scaled.w, .sourceH = scaled.h, .scale = spriteScale, .name = file.name, .path = file.path};

            if (slice)
            {
                ApplyNineSlice(sprite, scaled, *slice);
                return sprite;
            }

            if (GetEffectiveTrimMode(settings) == TrimMode::none)
            {
                sprite.image = std::move(scaled);
                return sprite;
            }

            auto trimmed {TrimImage(scaled, settings.trim.margin, settings.trim.threshold)};

            sprite.image = std::move(trimmed.image);
            sprite.offset = trimmed.offset;
            return sprite;
        }

        [[nodiscard]] std::expected<std::vector<Sprite>, std::string> LoadSprites(const std::vector<ImageFile> &files, const ProjectSettings &settings, ImageCache &cache, const std::stop_token stop)
        {
            std::vector<Sprite> sprites {};

            for (const auto &file : files)
            {
                if (stop.stop_requested())
                {
                    return std::unexpected(std::string {kCancelled});
                }

                auto sprite {LoadSprite(file, settings, cache)};

                if (!sprite)
                {
                    return std::unexpected(sprite.error());
                }

                sprites.push_back(std::move(*sprite));
            }

            cache.Prune();
            return sprites;
        }
    }

    std::expected<BuiltAtlas, std::string> BuildAtlas(const ProjectSettings &settings, const std::stop_token stop)
    {
        if (const auto valid {ValidateSettings(settings)}; !valid)
        {
            return std::unexpected(valid.error());
        }

        if (const auto valid {ValidateSmartFolders(settings.smartFolders)}; !valid)
        {
            return std::unexpected(valid.error());
        }

        ImageCache cache {0};
        return BuildAtlas(settings, ScanFolders(settings.smartFolders, settings.output, stop), cache, stop);
    }

    std::expected<BuiltAtlas, std::string> BuildAtlas(const ProjectSettings &settings, const std::vector<FolderScan> &scans, ImageCache &cache, const std::stop_token stop)
    {
        if (const auto valid {ValidateSettings(settings)}; !valid)
        {
            return std::unexpected(valid.error());
        }

        const auto limited {LimitToDataFormat(settings)};
        const auto files {MergeScans(scans)};

        if (!files)
        {
            return std::unexpected(files.error());
        }

        if (files->empty())
        {
            return std::unexpected("no images found in the smart folders");
        }

        auto sprites {LoadSprites(*files, limited, cache, stop)};

        if (!sprites)
        {
            return std::unexpected(sprites.error());
        }

        const auto links {FindStacks(*sprites, limited.stack)};
        const auto input {PreparePackInput(*sprites, links, limited)};
        const auto packed {Pack(input.sizes, limited.pack, input.hulls, input.upright, stop)};

        if (!packed)
        {
            return std::unexpected(packed.error());
        }

        auto layout {MakeLayout(*packed, input.packedIdx, links, limited.extrude)};
        auto images {ComposeAtlas(*sprites, links, layout, {.extrude = limited.extrude, .rotationTurns = GetFormatSupport(limited.dataFormat).rotationTurns, .isMasked = limited.pack.method == PlacingMethod::polygon})};

        if (!images)
        {
            return std::unexpected(images.error());
        }

        for (auto &image : *images)
        {
            ConvertPixels(image, limited.texture.pixel);
        }

        return BuiltAtlas {.layout = std::move(layout), .images = std::move(*images), .sprites = std::move(*sprites), .links = links};
    }

    std::expected<PackReport, std::string> RunPack(const ProjectSettings &settings)
    {
        const auto built {BuildAtlas(settings)};

        if (!built)
        {
            return std::unexpected(built.error());
        }

        return WriteAtlas(*built, settings);
    }
}
