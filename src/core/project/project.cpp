#include "core/project/project.hpp"
#include "core/project/settings.hpp"
#include "core/utf8.hpp"
#include <toml++/toml.hpp>
#include <fstream>
#include <utility>
#include <variant>

namespace pixelpack
{
    namespace
    {
        [[nodiscard]] bool IsDefaultOutput(const std::filesystem::path &output, const std::filesystem::path &projectPath)
        {
            return std::filesystem::absolute(output).lexically_normal() == std::filesystem::absolute(MakeDefaultOutput(projectPath)).lexically_normal();
        }

        [[nodiscard]] toml::array MakeInsetsArray(const Insets &insets)
        {
            return toml::array {insets.left, insets.top, insets.right, insets.bottom};
        }

        [[nodiscard]] toml::table MakeSliceTable(const NineSlice &slice)
        {
            toml::table table {};
            table.insert_or_assign("borders", MakeInsetsArray(slice.borders));
            table.insert_or_assign("fill-x", std::string {GetSliceFillName(slice.fillX)});
            table.insert_or_assign("fill-y", std::string {GetSliceFillName(slice.fillY)});

            if (slice.middleW > 0 || slice.middleH > 0)
            {
                table.insert_or_assign("middle", toml::array {slice.middleW, slice.middleH});
            }

            if (slice.padding != Insets {})
            {
                table.insert_or_assign("padding", MakeInsetsArray(slice.padding));
            }

            return table;
        }

        [[nodiscard]] std::string MakeProjectPath(const std::filesystem::path &path, const std::filesystem::path &baseDir)
        {
            const auto relative {baseDir.empty() ? path : path.lexically_relative(baseDir)};
            return ConvertToGenericUtf8(relative.empty() ? path : relative);
        }

        void AddSettingKeys(toml::table &table, const ProjectSettings &settings)
        {
            for (const auto &setting : GetSettings())
            {
                if (setting.isSaved(settings))
                {
                    std::visit([&table, &setting](const auto &value)
                    {
                        table.insert_or_assign(setting.key, value);
                    }, setting.read(settings));
                }
            }
        }

        void AddSpriteScales(toml::table &table, const SpriteScales &spriteScales, const std::filesystem::path &baseDir)
        {
            if (spriteScales.empty())
            {
                return;
            }

            const auto absoluteDir {MakeSpriteKey(baseDir)};
            toml::table scales {};

            for (const auto &[target, scale] : spriteScales)
            {
                scales.insert_or_assign(MakeProjectPath(MakeSpriteKey(target), absoluteDir), scale);
            }

            table.insert_or_assign("sprite-scales", std::move(scales));
        }

        void AddSpriteSlices(toml::table &table, const SpriteSlices &spriteSlices, const std::filesystem::path &baseDir)
        {
            if (spriteSlices.empty())
            {
                return;
            }

            const auto absoluteDir {MakeSpriteKey(baseDir)};
            toml::table slices {};

            for (const auto &[target, slice] : spriteSlices)
            {
                const auto key {MakeProjectPath(MakeSpriteKey(target), absoluteDir)};

                slice ? slices.insert_or_assign(key, MakeSliceTable(*slice)) : slices.insert_or_assign(key, false);
            }

            table.insert_or_assign("sprite-slices", std::move(slices));
        }

        void AddDisabledSprites(toml::table &table, const DisabledSprites &disabledSprites, const std::filesystem::path &baseDir)
        {
            if (disabledSprites.empty())
            {
                return;
            }

            const auto absoluteDir {MakeSpriteKey(baseDir)};
            toml::table disabled {};

            for (const auto &[target, isDisabled] : disabledSprites)
            {
                disabled.insert_or_assign(MakeProjectPath(MakeSpriteKey(target), absoluteDir), isDisabled);
            }

            table.insert_or_assign("disabled-sprites", std::move(disabled));
        }

        [[nodiscard]] toml::table MakeProjectTable(const ProjectSettings &settings, const std::filesystem::path &projectPath)
        {
            const auto baseDir {projectPath.parent_path()};
            toml::array folders {};

            for (const auto &folder : settings.smartFolders)
            {
                folders.push_back(MakeProjectPath(folder, baseDir));
            }

            toml::table table {};
            table.insert_or_assign("smart-folders", std::move(folders));
            AddSettingKeys(table, settings);

            if (!settings.output.empty() && !IsDefaultOutput(settings.output, projectPath))
            {
                table.insert_or_assign("output", MakeProjectPath(settings.output, baseDir));
            }

            AddSpriteScales(table, settings.spriteScales, baseDir);
            AddSpriteSlices(table, settings.spriteSlices, baseDir);
            AddDisabledSprites(table, settings.disabledSprites, baseDir);
            return table;
        }
    }

    bool IsSpriteDisabled(const DisabledSprites &disabled, const std::filesystem::path &path)
    {
        const auto rule {FindSpriteRule(disabled, path)};
        return rule != disabled.end() && rule->second;
    }

    Size ComputePackedSize(const ProjectSettings &settings, const std::filesystem::path &path, const int w, const int h)
    {
        const auto rule {FindSpriteRule(settings.spriteScales, path)};
        const auto factor {rule == settings.spriteScales.end() ? 1.0 : rule->second};
        const Size scaled {.w = ComputeScaledLength(w, settings.scale, factor), .h = ComputeScaledLength(h, settings.scale, factor)};
        const auto slice {FindNineSlice(settings.spriteSlices, path)};

        if (!slice || !GetFormatSupport(settings.dataFormat).canSlice || !ValidateNineSlice(*slice, w, h))
        {
            return scaled;
        }

        const auto packed {ScaleNineSlice(*slice, w, h, scaled.w, scaled.h)};
        const auto &borders {packed.borders};
        return {.w = borders.left + borders.right + ComputeStoredMiddle(scaled.w, borders.left, borders.right, packed.middleW, packed.fillX), .h = borders.top + borders.bottom + ComputeStoredMiddle(scaled.h, borders.top, borders.bottom, packed.middleH, packed.fillY)};
    }

    TrimMode GetEffectiveTrimMode(const ProjectSettings &settings) noexcept
    {
        return settings.pack.method == PlacingMethod::polygon ? TrimMode::polygon : settings.trim.mode;
    }

    ProjectSettings LimitToDataFormat(const ProjectSettings &settings)
    {
        const auto support {GetFormatSupport(settings.dataFormat)};
        const auto isPolygonTrim {GetEffectiveTrimMode(settings) == TrimMode::polygon && !support.canDrawPolygons};
        const auto isKeptTrim {settings.trim.mode == TrimMode::keepPosition && !support.canKeepPosition};
        auto limited {settings};

        limited.pack.canRotate = settings.pack.canRotate && support.canRotate;
        limited.pack.method = settings.pack.method == PlacingMethod::polygon && !support.canDrawPolygons ? PlacingMethod::maxRects : settings.pack.method;
        limited.stack.shouldStackFlipped = settings.stack.shouldStackFlipped && support.canStackFlipped;
        limited.stack.shouldStackRotated = settings.stack.shouldStackRotated && support.canStackRotated;
        limited.trim.mode = isPolygonTrim || isKeptTrim ? TrimMode::trim : settings.trim.mode;

        if (!support.canSlice)
        {
            limited.spriteSlices.clear();
        }

        return limited;
    }

    std::string_view GetDisabledModeName(const DisabledMode mode) noexcept
    {
        return FindOption(kDisabledModes, mode).name;
    }

    std::filesystem::path MakeSpriteKey(const std::filesystem::path &path)
    {
        const auto result {std::filesystem::absolute(path).lexically_normal()};
        return result.has_filename() ? result : result.parent_path();
    }

    std::filesystem::path MakeDefaultOutput(const std::filesystem::path &projectPath)
    {
        return projectPath.parent_path() / projectPath.stem();
    }

    std::filesystem::path MoveProjectOutput(const std::filesystem::path &output, const std::optional<std::filesystem::path> &previousPath, const std::filesystem::path &target)
    {
        if (output.empty() || !previousPath || output == MakeDefaultOutput(*previousPath))
        {
            return MakeDefaultOutput(target);
        }

        return output.parent_path() == previousPath->parent_path()
            ? target.parent_path() / output.filename()
            : output;
    }

    std::optional<NineSlice> FindNineSlice(const SpriteSlices &slices, const std::filesystem::path &path)
    {
        const auto rule {FindSpriteRule(slices, path)};
        return rule == slices.end() ? std::nullopt : rule->second;
    }

    std::expected<DisabledMode, std::string> ParseDisabledMode(const std::string_view name)
    {
        return ParseOption(kDisabledModes, name, "disabled mode");
    }

    std::expected<void, std::string> ValidateSpriteScale(const double scale)
    {
        if (!(scale >= kMinSpriteScale && scale <= kMaxSpriteScale))
        {
            return std::unexpected(std::format("the sprite scale must be between {} and {}", kMinSpriteScale, kMaxSpriteScale));
        }

        return {};
    }

    std::expected<void, std::string> SaveProject(const std::filesystem::path &path, const ProjectSettings &settings)
    {
        const auto table {MakeProjectTable(settings, path)};
        std::ofstream file(path, std::ios::binary);

        if (!file)
        {
            return std::unexpected("cannot open " + ConvertToUtf8(path));
        }

        file << toml::toml_formatter {table, toml::toml_formatter::default_flags | toml::format_flags::relaxed_float_precision} << '\n';

        if (!file)
        {
            return std::unexpected("cannot write " + ConvertToUtf8(path));
        }

        return {};
    }
}
