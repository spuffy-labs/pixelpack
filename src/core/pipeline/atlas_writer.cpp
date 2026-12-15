#include "core/exporter/atlas_export.hpp"
#include "core/pipeline/pipeline.hpp"
#include "core/utf8.hpp"
#include <algorithm>
#include <fstream>
#include <system_error>
#include <utility>

namespace pixelpack
{
    namespace
    {
        [[nodiscard]] std::size_t CountStacked(const std::vector<SpriteLink> &links)
        {
            std::size_t count {0};

            for (std::size_t idx {0}; idx < links.size(); ++idx)
            {
                count += links[idx].master != idx ? 1 : 0;
            }

            return count;
        }

        [[nodiscard]] std::size_t CountPlaceholders(const std::vector<Sprite> &sprites)
        {
            return static_cast<std::size_t>(std::ranges::count_if(sprites, &Sprite::isPlaceholder));
        }

        [[nodiscard]] std::filesystem::path MakeSheetPath(const std::filesystem::path &output, const std::string_view extension, const std::optional<std::size_t> sheet)
        {
            const auto suffix {sheet ? std::format("-{}", *sheet) : std::string {}};
            return std::filesystem::path {output}.concat(suffix).concat(extension);
        }

        [[nodiscard]] std::string ExportSheetJson(const BuiltAtlas &built, const ProjectSettings &settings, const AtlasExport &input, const std::size_t sheet, const bool isStrict)
        {
            return ExportJson({.sheet = sheet, .scalePercent = settings.scale, .isStrict = isStrict, .sprites = built.sprites, .links = built.links, .layout = built.layout, .imageName = input.imageNames[sheet], .pixelFormat = GetPixelFormatLabel(settings.texture.pixel), .trim = input.trim, .jsonLayout = settings.layout});
        }

        [[nodiscard]] std::string ExportSheetData(const BuiltAtlas &built, const ProjectSettings &settings, const AtlasExport &input, const std::size_t sheet)
        {
            switch (settings.dataFormat)
            {
            case DataFormat::sparrow: return ExportSparrowXml(input, sheet);
            case DataFormat::cocos: return ExportCocosPlist(input, sheet);
            case DataFormat::json: return ExportSheetJson(built, settings, input, sheet, false);
            case DataFormat::phaser: return ExportSheetJson(built, settings, input, sheet, true);
            case DataFormat::spine: return ExportSheetJson(built, settings, input, sheet, false);
            case DataFormat::godot: return ExportSheetJson(built, settings, input, sheet, false);
            }

            std::unreachable();
        }

        [[nodiscard]] std::expected<void, std::string> WriteText(const std::filesystem::path &path, const std::string_view text)
        {
            std::ofstream file(path, std::ios::binary);

            if (!file)
            {
                return std::unexpected("cannot open " + ConvertToUtf8(path));
            }

            file << text;

            if (!file)
            {
                return std::unexpected("cannot write " + ConvertToUtf8(path));
            }

            return {};
        }

        [[nodiscard]] std::expected<void, std::string> CreateParentDirectory(const std::filesystem::path &path)
        {
            const auto dir {path.parent_path()};

            if (dir.empty())
            {
                return {};
            }

            std::error_code error {};
            std::filesystem::create_directories(dir, error);

            if (error)
            {
                return std::unexpected(std::format("cannot create {}: {}", ConvertToUtf8(dir), error.message()));
            }

            return {};
        }

        [[nodiscard]] std::expected<void, std::string> WriteTextFile(const std::filesystem::path &path, const std::string_view text)
        {
            if (const auto created {CreateParentDirectory(path)}; !created)
            {
                return std::unexpected(created.error());
            }

            return WriteText(path, text);
        }

        [[nodiscard]] std::expected<void, std::string> WriteSheetFiles(const BuiltAtlas &built, const ProjectSettings &settings, const AtlasExport &input, PackReport &report)
        {
            for (std::size_t sheet {0}; sheet < input.imageNames.size(); ++sheet)
            {
                const auto path {MakeDataPath(settings.output, settings.dataFormat, settings.pack.canMultipack ? std::optional {sheet} : std::nullopt)};

                if (const auto written {WriteTextFile(path, ExportSheetData(built, settings, input, sheet))}; !written)
                {
                    return std::unexpected(written.error());
                }

                report.dataPaths.push_back(path);
            }

            return {};
        }

        [[nodiscard]] std::expected<void, std::string> WriteGodotFiles(const AtlasExport &input, const std::filesystem::path &dir, PackReport &report)
        {
            for (const auto &file : ExportGodotResources(input))
            {
                if (const auto written {WriteTextFile(dir / file.path, file.text)}; !written)
                {
                    return std::unexpected(written.error());
                }
            }

            report.dataPaths.push_back(dir);
            return {};
        }

        [[nodiscard]] std::expected<void, std::string> WriteData(const BuiltAtlas &built, const ProjectSettings &settings, const std::vector<std::string> &imageNames, PackReport &report)
        {
            const auto path {MakeDataPath(settings.output, settings.dataFormat)};
            const auto dataName {ConvertToUtf8(path.filename())};
            const AtlasExport input {.isPremultiplied = settings.texture.transparency == Transparency::premultiply, .sprites = built.sprites, .layout = built.layout, .imageNames = imageNames, .dataName = dataName, .trim = GetEffectiveTrimMode(settings), .pixel = settings.texture.pixel};

            switch (settings.dataFormat)
            {
            case DataFormat::spine:
                report.dataPaths.push_back(path);
                return WriteTextFile(path, ExportSpineAtlas(input));
            case DataFormat::godot: return WriteGodotFiles(input, path, report);
            case DataFormat::json: return WriteSheetFiles(built, settings, input, report);
            case DataFormat::phaser: return WriteSheetFiles(built, settings, input, report);
            case DataFormat::sparrow: return WriteSheetFiles(built, settings, input, report);
            case DataFormat::cocos: return WriteSheetFiles(built, settings, input, report);
            }

            std::unreachable();
        }

        [[nodiscard]] std::vector<std::filesystem::path> MakeImagePaths(const ProjectSettings &settings, const std::size_t count)
        {
            std::vector<std::filesystem::path> paths {};

            for (std::size_t sheet {0}; sheet < count; ++sheet)
            {
                paths.push_back(MakeImagePath(settings.output, settings.texture.format, settings.pack.canMultipack ? std::optional {sheet} : std::nullopt));
            }

            return paths;
        }

        void ReportProgress(const WriteProgress &progress, const std::size_t done, const std::size_t total, const std::string &step)
        {
            if (progress)
            {
                progress(done, total, step);
            }
        }
    }

    std::filesystem::path MakeImagePath(const std::filesystem::path &output, const TextureFormat format, const std::optional<std::size_t> sheet)
    {
        return MakeSheetPath(output, GetExtension(format), sheet);
    }

    std::filesystem::path MakeDataPath(const std::filesystem::path &output, const DataFormat format, const std::optional<std::size_t> sheet)
    {
        switch (format)
        {
        case DataFormat::spine: return std::filesystem::path {output}.concat(".atlas");
        case DataFormat::godot: return output;
        case DataFormat::json: return MakeSheetPath(output, ".json", sheet);
        case DataFormat::phaser: return MakeSheetPath(output, ".json", sheet);
        case DataFormat::sparrow: return MakeSheetPath(output, ".xml", sheet);
        case DataFormat::cocos: return MakeSheetPath(output, ".plist", sheet);
        }

        std::unreachable();
    }

    std::expected<PackReport, std::string> WriteAtlas(const BuiltAtlas &built, const ProjectSettings &settings, const WriteProgress &progress)
    {
        if (settings.output.empty())
        {
            return std::unexpected("no output path specified");
        }

        const auto limited {LimitToDataFormat(settings)};
        const auto imagePaths {MakeImagePaths(limited, built.images.size())};
        const auto total {imagePaths.size() + 1};
        std::vector<std::string> imageNames {};
        
        PackReport report
        {
            .spriteCount = built.sprites.size() - CountPlaceholders(built.sprites),
            .stackedCount = CountStacked(built.links),
            .disabledCount = built.disabledCount,
            .sheets = built.layout.sheets
        };

        for (std::size_t sheet {0}; sheet < imagePaths.size(); ++sheet)
        {
            const auto &path {imagePaths[sheet]};

            if (const auto created {CreateParentDirectory(path)}; !created)
            {
                return std::unexpected(created.error());
            }

            ReportProgress(progress, sheet, total, "Encoding " + ConvertToUtf8(path.filename()));

            if (const auto written {WriteTexture(built.images[sheet], path, limited.texture)}; !written)
            {
                return std::unexpected(written.error());
            }

            imageNames.push_back(ConvertToUtf8(path.filename()));
            report.imagePaths.push_back(path);
        }

        ReportProgress(progress, imagePaths.size(), total, "Writing " + ConvertToUtf8(MakeDataPath(limited.output, limited.dataFormat).filename()));

        if (const auto written {WriteData(built, limited, imageNames, report)}; !written)
        {
            return std::unexpected(written.error());
        }

        ReportProgress(progress, total, total, "Done");
        return report;
    }
}
