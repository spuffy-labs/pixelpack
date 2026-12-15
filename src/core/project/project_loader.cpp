#include "core/project/project.hpp"
#include "core/project/settings.hpp"
#include "core/utf8.hpp"
#include <toml++/toml.hpp>
#include <utility>

namespace pixelpack
{
    namespace
    {
        constexpr std::array kStructuralKeys
        {
            "smart-folders",
            "sprite-scales",
            "sprite-slices",
            "disabled-sprites",
            "output"
        };

        constexpr std::array kSliceKeys
        {
            "borders",
            "padding",
            "fill-x",
            "fill-y",
            "middle"
        };

        struct ProjectPaths
        {
            std::string output {};
            std::vector<std::string> smartFolders {};
        };

        template <typename T>
        [[nodiscard]] std::optional<std::string> ReadKey(const toml::table &table, const std::string_view key, T &target)
        {
            const auto *const node {table.get(key)};

            if (!node)
            {
                return std::nullopt;
            }

            const auto value {node->value<T>()};

            if (!value)
            {
                return std::format("'{}' has the wrong type or an invalid value", key);
            }

            target = *value;
            return std::nullopt;
        }

        [[nodiscard]] std::optional<std::string> ParseKey(const std::string_view text, const auto Parse, auto &target)
        {
            if (text.empty())
            {
                return std::nullopt;
            }

            const auto parsed {Parse(text)};

            if (!parsed)
            {
                return parsed.error();
            }

            target = *parsed;
            return std::nullopt;
        }

        [[nodiscard]] std::optional<std::string> FindFirstError(const std::span<const std::optional<std::string>> errors)
        {
            for (const auto &error : errors)
            {
                if (error)
                {
                    return error;
                }
            }

            return std::nullopt;
        }

        [[nodiscard]] std::optional<std::string> FindUnknownKey(const toml::table &table)
        {
            for (const auto &[key, value] : table)
            {
                if (!FindSetting(key.str()) && !std::ranges::contains(kStructuralKeys, key.str()))
                {
                    return std::format("unknown key '{}'", key.str());
                }
            }

            return std::nullopt;
        }

        [[nodiscard]] std::optional<std::string> ReadStringArray(const toml::table &table, const std::string_view key, std::vector<std::string> &target)
        {
            const auto *const node {table.get(key)};

            if (!node)
            {
                return std::nullopt;
            }

            const auto *const array {node->as_array()};

            if (!array)
            {
                return std::format("'{}' must be an array of strings", key);
            }

            for (const auto &element : *array)
            {
                const auto value {element.value<std::string>()};

                if (!value)
                {
                    return std::format("'{}' must be an array of strings", key);
                }

                target.push_back(*value);
            }

            return std::nullopt;
        }

        [[nodiscard]] std::optional<std::string> ReadSpriteScales(const toml::table &table, const std::filesystem::path &baseDir, SpriteScales &target)
        {
            const auto *const node {table.get("sprite-scales")};

            if (!node)
            {
                return std::nullopt;
            }

            const auto *const scales {node->as_table()};

            if (!scales)
            {
                return "'sprite-scales' must be a table of paths and scale factors";
            }

            for (const auto &[key, value] : *scales)
            {
                const auto scale {value.value<double>()};

                if (!scale)
                {
                    return std::format("the sprite scale of '{}' must be a number", key.str());
                }

                if (const auto valid {ValidateSpriteScale(*scale)}; !valid)
                {
                    return std::format("'{}': {}", key.str(), valid.error());
                }

                target.insert_or_assign(MakeSpriteKey(baseDir / ConvertFromUtf8(key.str())), *scale);
            }

            return std::nullopt;
        }

        template <std::size_t N>
        [[nodiscard]] std::optional<std::string> ReadInts(const toml::table &table, const std::string_view key, std::array<int, N> &values, const std::string_view meaning)
        {
            const auto error {std::format("'{}' must be {} whole numbers: {}", key, N, meaning)};
            const auto *const array {table.get(key)->as_array()};

            if (!array || array->size() != N)
            {
                return error;
            }

            for (std::size_t idx {0}; idx < N; ++idx)
            {
                const auto value {(*array)[idx].value<int>()};

                if (!value)
                {
                    return error;
                }

                values[idx] = *value;
            }

            return std::nullopt;
        }

        [[nodiscard]] std::optional<std::string> ReadInsets(const toml::table &table, const std::string_view key, Insets &target)
        {
            if (!table.contains(key))
            {
                return std::nullopt;
            }

            std::array<int, 4> values {};

            if (const auto error {ReadInts(table, key, values, "left, top, right and bottom")})
            {
                return error;
            }

            target = {.left = values[0], .top = values[1], .right = values[2], .bottom = values[3]};
            return std::nullopt;
        }

        [[nodiscard]] std::optional<std::string> ReadMiddle(const toml::table &table, NineSlice &slice)
        {
            if (!table.contains("middle"))
            {
                return std::nullopt;
            }

            std::array<int, 2> values {};

            if (const auto error {ReadInts(table, "middle", values, "width and height of the middle in the atlas, 0 to keep it whole")})
            {
                return error;
            }

            slice.middleW = values[0];
            slice.middleH = values[1];
            return std::nullopt;
        }

        [[nodiscard]] std::expected<NineSlice, std::string> ReadSlice(const toml::table &table)
        {
            for (const auto &[key, value] : table)
            {
                if (!std::ranges::contains(kSliceKeys, key.str()))
                {
                    return std::unexpected(std::format("unknown key '{}'", key.str()));
                }
            }

            if (!table.contains("borders"))
            {
                return std::unexpected("'borders' is missing");
            }

            NineSlice slice {};
            std::string fillX {};
            std::string fillY {};

            const std::array errors
            {
                ReadInsets(table, "borders", slice.borders),
                ReadInsets(table, "padding", slice.padding),
                ReadMiddle(table, slice),
                ReadKey(table, "fill-x", fillX),
                ReadKey(table, "fill-y", fillY),
                ParseKey(fillX, ParseSliceFill, slice.fillX),
                ParseKey(fillY, ParseSliceFill, slice.fillY)
            };

            if (const auto error {FindFirstError(errors)})
            {
                return std::unexpected(*error);
            }

            if (const auto valid {ValidateNineSlice(slice)}; !valid)
            {
                return std::unexpected(valid.error());
            }

            return slice;
        }

        [[nodiscard]] std::expected<std::optional<NineSlice>, std::string> ReadSliceRule(const toml::node &node)
        {
            if (const auto isEnabled {node.value<bool>()})
            {
                if (*isEnabled)
                {
                    return std::unexpected("write the 9-slice as a table, or false to turn it off");
                }

                return std::optional<NineSlice> {};
            }

            const auto *const table {node.as_table()};

            if (!table)
            {
                return std::unexpected("the 9-slice must be a table, or false to turn it off");
            }

            return ReadSlice(*table);
        }

        [[nodiscard]] std::optional<std::string> ReadSpriteSlices(const toml::table &table, const std::filesystem::path &baseDir, SpriteSlices &target)
        {
            const auto *const node {table.get("sprite-slices")};

            if (!node)
            {
                return std::nullopt;
            }

            const auto *const slices {node->as_table()};

            if (!slices)
            {
                return "'sprite-slices' must be a table of paths and 9-slices";
            }

            for (const auto &[key, value] : *slices)
            {
                const auto slice {ReadSliceRule(value)};

                if (!slice)
                {
                    return std::format("sprite-slices '{}': {}", key.str(), slice.error());
                }

                target.insert_or_assign(MakeSpriteKey(baseDir / ConvertFromUtf8(key.str())), *slice);
            }

            return std::nullopt;
        }

        [[nodiscard]] std::optional<std::string> ReadDisabledSprites(const toml::table &table, const std::filesystem::path &baseDir, DisabledSprites &target)
        {
            const auto *const node {table.get("disabled-sprites")};

            if (!node)
            {
                return std::nullopt;
            }

            const auto *const disabled {node->as_table()};

            if (!disabled)
            {
                return "'disabled-sprites' must be a table of paths and booleans";
            }

            for (const auto &[key, value] : *disabled)
            {
                const auto *const isDisabled {value.as_boolean()};

                if (!isDisabled)
                {
                    return std::format("disabled-sprites '{}' must be true or false", key.str());
                }

                target.insert_or_assign(MakeSpriteKey(baseDir / ConvertFromUtf8(key.str())), isDisabled->get());
            }

            return std::nullopt;
        }

        template <typename T>
        [[nodiscard]] std::optional<SettingValue> ReadNodeAs(const toml::node &node)
        {
            const auto value {node.value<T>()};
            return value ? std::optional<SettingValue> {*value} : std::nullopt;
        }

        [[nodiscard]] std::optional<SettingValue> ReadNodeValue(const toml::node &node, const SettingKind kind)
        {
            switch (kind)
            {
            case SettingKind::integer: return ReadNodeAs<int>(node);
            case SettingKind::boolean: return ReadNodeAs<bool>(node);
            case SettingKind::text: return ReadNodeAs<std::string>(node);
            }

            std::unreachable();
        }

        [[nodiscard]] std::optional<std::string> ReadPaths(const toml::table &table, ProjectPaths &paths)
        {
            const std::array errors
            {
                ReadStringArray(table, "smart-folders", paths.smartFolders),
                ReadKey(table, "output", paths.output)
            };

            return FindFirstError(errors);
        }

        [[nodiscard]] std::optional<std::string> ReadSettingKeys(const toml::table &table, ProjectSettings &settings)
        {
            for (const auto &setting : GetSettings())
            {
                const auto *const node {table.get(setting.key)};

                if (!node)
                {
                    continue;
                }

                const auto value {ReadNodeValue(*node, setting.kind)};

                if (!value)
                {
                    return std::format("'{}' has the wrong type or an invalid value", setting.key);
                }

                if (const auto applied {ApplySetting(setting, settings, *value)}; !applied)
                {
                    return applied.error();
                }
            }

            return std::nullopt;
        }

        [[nodiscard]] std::optional<std::string> ValidateTextureSettings(const TextureSettings &texture)
        {
            const auto valid {ValidateTexture(texture)};
            return valid ? std::nullopt : std::optional {valid.error()};
        }

        [[nodiscard]] std::optional<std::string> ReadSettings(const toml::table &table, const std::filesystem::path &baseDir, ProjectSettings &settings, ProjectPaths &paths)
        {
            if (const auto error {FindUnknownKey(table)})
            {
                return error;
            }

            if (const auto error {ReadPaths(table, paths)})
            {
                return error;
            }

            if (const auto error {ReadSettingKeys(table, settings)})
            {
                return error;
            }

            if (const auto error {ValidateTextureSettings(settings.texture)})
            {
                return error;
            }

            if (const auto error {ReadSpriteScales(table, baseDir, settings.spriteScales)})
            {
                return error;
            }

            if (const auto error {ReadSpriteSlices(table, baseDir, settings.spriteSlices)})
            {
                return error;
            }

            if (const auto error {ReadDisabledSprites(table, baseDir, settings.disabledSprites)})
            {
                return error;
            }

            return std::nullopt;
        }

        void AddSmartFolders(const ProjectPaths &paths, const std::filesystem::path &baseDir, std::vector<std::filesystem::path> &smartFolders)
        {
            for (const auto &folder : paths.smartFolders)
            {
                smartFolders.push_back((baseDir / ConvertFromUtf8(folder)).lexically_normal());
            }
        }
    }

    std::expected<ProjectSettings, std::string> LoadProject(const std::filesystem::path &path)
    {
        const auto parsed {toml::parse_file(ConvertToUtf8(path))};

        if (!parsed)
        {
            return std::unexpected(std::format("{}: {}", ConvertToUtf8(path), parsed.error().description()));
        }

        const auto baseDir {path.parent_path()};
        ProjectSettings settings {};
        ProjectPaths paths {};

        if (const auto error {ReadSettings(parsed.table(), baseDir, settings, paths)})
        {
            return std::unexpected(std::format("{}: {}", ConvertToUtf8(path), *error));
        }

        AddSmartFolders(paths, baseDir, settings.smartFolders);
        settings.output = (paths.output.empty() ? MakeDefaultOutput(path) : baseDir / ConvertFromUtf8(paths.output)).lexically_normal();
        return settings;
    }
}
