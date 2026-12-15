#include "cli/run.hpp"
#include "core/pipeline/pipeline.hpp"
#include "core/project/settings.hpp"
#include "core/version.hpp"
#include "core/utf8.hpp"
#include <CLI/CLI.hpp>
#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <map>
#include <optional>
#include <print>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace pixelpack::cli
{
    namespace
    {
        struct PackArgs
        {
            std::optional<std::string> projectPath {};
            std::optional<std::string> output {};
            std::map<std::size_t, SettingValue> settings {};
            std::vector<std::string> inputs {};
            std::vector<std::string> spriteScales {};
            std::vector<std::string> nineSlices {};
            std::vector<std::string> disabled {};
        };

        [[nodiscard]] std::expected<void, std::string> AddSpriteScale(const std::string &rule, SpriteScales &scales)
        {
            const auto separator {rule.rfind('=')};

            if (separator == std::string::npos || separator == 0)
            {
                return std::unexpected(std::format("invalid sprite scale '{}' (expected PATH=FACTOR)", rule));
            }

            auto scale {0.0};
            const auto *const first {rule.data() + separator + 1};
            const auto *const last {rule.data() + rule.size()};
            const auto result {std::from_chars(first, last, scale)};

            if (result.ec != std::errc {} || result.ptr != last)
            {
                return std::unexpected(std::format("invalid sprite scale '{}' (expected PATH=FACTOR)", rule));
            }

            if (const auto valid {ValidateSpriteScale(scale)}; !valid)
            {
                return std::unexpected(std::format("'{}': {}", rule, valid.error()));
            }

            scales.insert_or_assign(MakeSpriteKey(rule.substr(0, separator)), scale);
            return {};
        }

        [[nodiscard]] std::optional<Insets> ParseBorders(const std::string_view text)
        {
            std::array<int, 4> values {};
            const auto *first {text.data()};
            const auto *const last {text.data() + text.size()};

            for (std::size_t idx {0}; idx < values.size(); ++idx)
            {
                const auto result {std::from_chars(first, last, values[idx])};
                const auto *const expectedEnd {idx + 1 == values.size() ? last : std::find(first, last, ',')};

                if (result.ec != std::errc {} || result.ptr != expectedEnd || (expectedEnd == last && idx + 1 != values.size()))
                {
                    return std::nullopt;
                }

                first = result.ptr + 1;
            }

            return Insets {.left = values[0], .top = values[1], .right = values[2], .bottom = values[3]};
        }

        [[nodiscard]] std::expected<void, std::string> AddNineSlice(const std::string &rule, SpriteSlices &slices)
        {
            const auto separator {rule.rfind('=')};
            const auto borders {separator == std::string::npos || separator == 0 ? std::nullopt : ParseBorders(std::string_view {rule}.substr(separator + 1))};

            if (!borders)
            {
                return std::unexpected(std::format("invalid 9-slice '{}' (expected PATH=LEFT,TOP,RIGHT,BOTTOM)", rule));
            }

            const NineSlice slice {.borders = *borders};

            if (const auto valid {ValidateNineSlice(slice)}; !valid)
            {
                return std::unexpected(std::format("'{}': {}", rule, valid.error()));
            }

            slices.insert_or_assign(MakeSpriteKey(rule.substr(0, separator)), slice);
            return {};
        }

        [[nodiscard]] std::expected<void, std::string> ApplyGivenSettings(const PackArgs &args, ProjectSettings &settings)
        {
            const auto available {GetSettings()};

            for (const auto &[idx, value] : args.settings)
            {
                if (const auto applied {ApplySetting(available[idx], settings, value)}; !applied)
                {
                    return applied;
                }
            }

            return {};
        }

        void ApplyPaths(const PackArgs &args, ProjectSettings &settings)
        {
            if (!args.inputs.empty())
            {
                settings.smartFolders.assign(args.inputs.begin(), args.inputs.end());
            }

            if (args.output)
            {
                settings.output = *args.output;
            }
        }

        [[nodiscard]] std::expected<ProjectSettings, std::string> BuildSettings(const PackArgs &args)
        {
            auto settings {args.projectPath ? LoadProject(*args.projectPath) : ProjectSettings {}};

            if (!settings)
            {
                return settings;
            }

            if (const auto applied {ApplyGivenSettings(args, *settings)}; !applied)
            {
                return std::unexpected(applied.error());
            }

            ApplyPaths(args, *settings);

            for (const auto &rule : args.spriteScales)
            {
                if (const auto added {AddSpriteScale(rule, settings->spriteScales)}; !added)
                {
                    return std::unexpected(added.error());
                }
            }

            for (const auto &rule : args.nineSlices)
            {
                if (const auto added {AddNineSlice(rule, settings->spriteSlices)}; !added)
                {
                    return std::unexpected(added.error());
                }
            }

            for (const auto &path : args.disabled)
            {
                settings->disabledSprites.insert_or_assign(MakeSpriteKey(path), true);
            }

            return settings;
        }

        [[nodiscard]] int RunPackCommand(const PackArgs &args, std::ostream &out, std::ostream &err)
        {
            const auto settings {BuildSettings(args)};

            if (!settings)
            {
                std::println(err, "error: {}", settings.error());
                return 1;
            }

            const auto report {RunPack(*settings)};

            if (!report)
            {
                std::println(err, "error: {}", report.error());
                return 1;
            }

            const auto disabled {report->disabledCount > 0 ? std::format(", {} disabled", report->disabledCount) : std::string {}};
            
            std::println(out, "Packed {} sprites ({} stacked{}) into {} atlas(es)", report->spriteCount, report->stackedCount, disabled, report->sheets.size());

            for (std::size_t idx {0}; idx < report->sheets.size(); ++idx)
            {
                std::println(out, "  {} ({}x{})", ConvertToUtf8(report->imagePaths[idx]), report->sheets[idx].w, report->sheets[idx].h);
            }

            for (const auto &path : report->dataPaths)
            {
                std::println(out, "  {}", ConvertToUtf8(path));
            }

            return 0;
        }

        [[nodiscard]] CLI::Validator MakeIntegerCheck(const Setting &setting)
        {
            if (setting.max == kNoMaximum && setting.min == 0)
            {
                return CLI::NonNegativeNumber;
            }

            if (setting.max == kNoMaximum && setting.min == 1)
            {
                return CLI::PositiveNumber;
            }

            return CLI::Range(setting.min, setting.max);
        }

        void AddSettingOption(CLI::App &command, PackArgs &args, const std::size_t idx)
        {
            const auto &setting {GetSettings()[idx]};
            const auto name {std::format("--{}", setting.key)};
            const std::string help {setting.help};
            const auto Store = [&args, idx](SettingValue value)
            {
                args.settings.insert_or_assign(idx, std::move(value));
            };

            switch (setting.kind)
            {
            case SettingKind::integer: command.add_option_function<int>(name, [Store](const int &number) {Store(number);}, help)->check(MakeIntegerCheck(setting)); return;
            case SettingKind::boolean: command.add_flag_function(name, [Store](const std::int64_t) {Store(true);}, help); return;
            case SettingKind::text: command.add_option_function<std::string>(name, [Store](const std::string &text) {Store(text);}, help); return;
            }

            std::unreachable();
        }

        void AddPackOptions(CLI::App &command, PackArgs &args)
        {
            command.add_option("input", args.inputs, "Smart folders with the images (searched recursively)")->check(CLI::ExistingDirectory);
            command.add_option("-o,--output", args.output, "Output base path: writes <output>.<texture format> and the data file named after it");

            for (std::size_t idx {0}; idx < GetSettings().size(); ++idx)
            {
                AddSettingOption(command, args, idx);
            }

            command.add_option("--sprite-scale", args.spriteScales, "Scale of one sprite or of every sprite in a folder, as PATH=FACTOR (0.01-1); repeat for more. Multiplies --scale; the factor is written to the frame in the JSON")->allow_extra_args(false)->take_all();
            command.add_option("--nine-slice", args.nineSlices, "9-slice borders of one sprite or of every sprite in a folder, as PATH=LEFT,TOP,RIGHT,BOTTOM in image pixels; repeat for more. Sliced sprites are not trimmed and get a \"nineSlice\" object in the JSON")->allow_extra_args(false)->take_all();
            command.add_option("--disable", args.disabled, "Leave out one sprite or every sprite in a folder, as PATH; repeat for more. --disabled-mode chooses whether they become a magenta placeholder or disappear")->allow_extra_args(false)->take_all();
            command.add_option("-p,--project", args.projectPath, "PixelPack project file (TOML)")->check(CLI::ExistingFile);
        }
    }

    int Run(const std::span<const std::string> arguments, std::ostream &out, std::ostream &err)
    {
        CLI::App app {"Texture atlas packer", "pixelpack"};
        app.set_version_flag("--version", std::string {GetVersion()});
        app.require_subcommand(1);

        PackArgs packArgs {};
        AddPackOptions(*app.add_subcommand("pack", "Pack smart folders of images into an atlas"), packArgs);

        try
        {
            app.parse(std::vector<std::string> {arguments.rbegin(), arguments.rend()});
        }
        catch (const CLI::ParseError &error)
        {
            return app.exit(error, out, err);
        }

        return RunPackCommand(packArgs, out, err);
    }
}
