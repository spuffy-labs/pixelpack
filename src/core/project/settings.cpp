#include "core/project/settings.hpp"
#include <algorithm>
#include <array>
#include <format>
#include <utility>

namespace pixelpack
{
    namespace
    {
        [[nodiscard]] bool IsAlwaysSaved(const ProjectSettings &) noexcept
        {
            return true;
        }

        [[nodiscard]] bool HasSharedLimit(const ProjectSettings &settings) noexcept
        {
            return settings.pack.maxW == settings.pack.maxH;
        }

        [[nodiscard]] bool HasSeparateLimits(const ProjectSettings &settings) noexcept
        {
            return !HasSharedLimit(settings);
        }

        [[nodiscard]] bool HasFixedWidth(const ProjectSettings &settings) noexcept
        {
            return settings.pack.fixedW > 0;
        }

        [[nodiscard]] bool HasFixedHeight(const ProjectSettings &settings) noexcept
        {
            return settings.pack.fixedH > 0;
        }

        [[nodiscard]] bool HasCompression(const ProjectSettings &settings) noexcept
        {
            return FindCompressionRange(settings.texture.format).has_value();
        }

        template <auto Member, auto... Rest>
        [[nodiscard]] constexpr auto &Select(auto &object) noexcept
        {
            if constexpr (sizeof...(Rest) == 0)
            {
                return object.*Member;
            }
            else
            {
                return Select<Rest...>(object.*Member);
            }
        }

        template <auto... Members>
        [[nodiscard]] SettingValue ReadValue(const ProjectSettings &settings)
        {
            return Select<Members...>(settings);
        }

        template <auto GetName, auto... Members>
        [[nodiscard]] SettingValue ReadName(const ProjectSettings &settings)
        {
            return std::string {GetName(Select<Members...>(settings))};
        }

        template <auto... Members>
        [[nodiscard]] std::expected<void, std::string> AssignInteger(ProjectSettings &settings, const SettingValue &value)
        {
            Select<Members...>(settings) = std::get<int>(value);
            return {};
        }

        template <auto... Members>
        [[nodiscard]] std::expected<void, std::string> AssignBoolean(ProjectSettings &settings, const SettingValue &value)
        {
            Select<Members...>(settings) = std::get<bool>(value);
            return {};
        }

        template <auto Parse, auto... Members>
        [[nodiscard]] std::expected<void, std::string> AssignName(ProjectSettings &settings, const SettingValue &value)
        {
            const auto parsed {Parse(std::get<std::string>(value))};

            if (!parsed)
            {
                return std::unexpected(parsed.error());
            }

            Select<Members...>(settings) = *parsed;
            return {};
        }

        [[nodiscard]] std::expected<void, std::string> AssignSharedLimit(ProjectSettings &settings, const SettingValue &value)
        {
            settings.pack.maxW = std::get<int>(value);
            settings.pack.maxH = settings.pack.maxW;
            return {};
        }

        [[nodiscard]] std::expected<void, std::string> AssignTextureFormat(ProjectSettings &settings, const SettingValue &value)
        {
            const auto format {ParseTextureFormat(std::get<std::string>(value))};

            if (!format)
            {
                return std::unexpected(format.error());
            }

            settings.texture = ChangeTextureFormat(settings.texture, *format);
            return {};
        }

        [[nodiscard]] constexpr Setting AssignWith(Setting setting, const SettingAssigner assign) noexcept
        {
            setting.assign = assign;
            return setting;
        }

        [[nodiscard]] constexpr Setting SaveWhen(Setting setting, const SettingFilter isSaved) noexcept
        {
            setting.isSaved = isSaved;
            return setting;
        }

        template <auto... Members>
        [[nodiscard]] constexpr Setting MakeInteger(const std::string_view key, const std::string_view help, const int min, const int max = kNoMaximum) noexcept
        {
            return {.min = min, .max = max, .kind = SettingKind::integer, .key = key, .help = help, .assign = AssignInteger<Members...>, .read = ReadValue<Members...>, .isSaved = IsAlwaysSaved};
        }

        template <auto... Members>
        [[nodiscard]] constexpr Setting MakeBoolean(const std::string_view key, const std::string_view help) noexcept
        {
            return {.kind = SettingKind::boolean, .key = key, .help = help, .assign = AssignBoolean<Members...>, .read = ReadValue<Members...>, .isSaved = IsAlwaysSaved};
        }

        template <auto Parse, auto GetName, auto... Members>
        [[nodiscard]] constexpr Setting MakeName(const std::string_view key, const std::string_view help) noexcept
        {
            return {.kind = SettingKind::text, .key = key, .help = help, .assign = AssignName<Parse, Members...>, .read = ReadName<GetName, Members...>, .isSaved = IsAlwaysSaved};
        }

        [[nodiscard]] std::string DescribeRange(const Setting &setting)
        {
            return setting.max == kNoMaximum
                ? std::format("'{}' must be at least {}", setting.key, setting.min)
                : std::format("'{}' must be between {} and {}", setting.key, setting.min, setting.max);
        }

        constexpr std::array kSettings
        {
            AssignWith(SaveWhen(MakeInteger<&ProjectSettings::pack, &PackSettings::maxW>("max-size", "Maximum atlas width and height", 1), HasSharedLimit), AssignSharedLimit),
            SaveWhen(MakeInteger<&ProjectSettings::pack, &PackSettings::maxW>("max-width", "Maximum atlas width (overrides --max-size)", 1), HasSeparateLimits),
            SaveWhen(MakeInteger<&ProjectSettings::pack, &PackSettings::maxH>("max-height", "Maximum atlas height (overrides --max-size)", 1), HasSeparateLimits),
            SaveWhen(MakeInteger<&ProjectSettings::pack, &PackSettings::fixedW>("fixed-width", "Exact atlas width (default: chosen by the packer)", 1), HasFixedWidth),
            SaveWhen(MakeInteger<&ProjectSettings::pack, &PackSettings::fixedH>("fixed-height", "Exact atlas height (default: chosen by the packer)", 1), HasFixedHeight),
            MakeName<ParseSizeConstraint, GetSizeConstraintName, &ProjectSettings::pack, &PackSettings::constraint>("size-constraint", "Atlas sizes the packer may choose: any, multiple-of-4 or power-of-2"),
            MakeBoolean<&ProjectSettings::pack, &PackSettings::shouldForceSquare>("force-square", "Make the atlas square"),
            MakeInteger<&ProjectSettings::pack, &PackSettings::padding>("padding", "Pixels between sprites (shape padding)", 0),
            MakeName<ParseJsonLayout, GetJsonLayoutName, &ProjectSettings::layout>("format", "JSON layout: array or hash"),
            MakeName<ParseDataFormat, GetDataFormatName, &ProjectSettings::dataFormat>("data-format", "Data file format: json (<output>.json with every PixelPack feature), phaser (plain TexturePacker <output>.json), sparrow (<output>.xml), cocos2d (<output>.plist), spine (<output>.atlas for Spine and libGDX) or godot (<output>/ with a .tres resource per sprite)"),
            AssignWith(MakeName<ParseTextureFormat, GetTextureFormatName, &ProjectSettings::texture, &TextureSettings::format>("texture-format", "Texture file format: png, jpeg, bmp or tga"), AssignTextureFormat),
            MakeName<ParsePixelFormat, GetPixelFormatName, &ProjectSettings::texture, &TextureSettings::pixel>("pixel-format", "Pixel format: rgba8888, rgba4444, rgba5551, rgb888, rgb565, gray-alpha, gray or alpha"),
            SaveWhen(MakeInteger<&ProjectSettings::texture, &TextureSettings::compression>("compression", "PNG compression level (0-9) or JPEG quality (1-100)", 0), HasCompression),
            MakeName<ParseTransparency, GetTransparencyName, &ProjectSettings::texture, &TextureSettings::transparency>("transparency", "Transparent pixels: keep, clear, bleed or premultiply"),
            MakeInteger<&ProjectSettings::scale>("scale", "Scale of the sprites in percent (1-100)", kMinScale, kMaxScale),
            MakeName<ParseScaleMode, GetScaleModeName, &ProjectSettings::scaleMode>("scale-mode", "Scaling filter: nearest, box, bilinear, bicubic, mitchell or lanczos"),
            MakeName<ParsePlacingMethod, GetPlacingMethodName, &ProjectSettings::pack, &PackSettings::method>("placing-method", "Placing method: basic, grid, max-rects or polygon"),
            MakeName<ParsePackMode, GetPackModeName, &ProjectSettings::pack, &PackSettings::mode>("pack-mode", "Packing effort: fast, good or best (best is slower and gives the smallest atlas)"),
            MakeName<ParseHeuristic, GetHeuristicName, &ProjectSettings::pack, &PackSettings::heuristic>("heuristic", "MaxRects heuristic: best, short-side-fit, long-side-fit, area-fit, bottom-left or contact-point"),
            MakeBoolean<&ProjectSettings::pack, &PackSettings::canMultipack>("multipack", "Use as many atlases as needed: writes <output>-<n> files"),
            MakeBoolean<&ProjectSettings::pack, &PackSettings::canRotate>("rotate", "Allow 90 degree rotation of the sprites"),
            MakeBoolean<&ProjectSettings::stack, &StackSettings::shouldStackIdentical>("stack-identical", "Store identical sprites once"),
            MakeBoolean<&ProjectSettings::stack, &StackSettings::shouldStackFlipped>("stack-flipped", "Store sprites that are flipped copies of another one once"),
            MakeBoolean<&ProjectSettings::stack, &StackSettings::shouldStackRotated>("stack-rotated", "Store sprites that are rotated copies of another one once"),
            MakeName<ParseTrimMode, GetTrimModeName, &ProjectSettings::trim, &TrimSettings::mode>("trim-mode", "Trim mode: none, trim, trim-keep-position, trim-flush-position or polygon"),
            MakeInteger<&ProjectSettings::trim, &TrimSettings::margin>("trim-margin", "Transparent pixels kept around a trimmed sprite (default 1)", kMinTrimMargin, kMaxTrimMargin),
            MakeInteger<&ProjectSettings::trim, &TrimSettings::threshold>("transparency-threshold", "Pixels with an alpha below this value count as transparent when trimming (1-255)", kMinThreshold, kMaxThreshold),
            MakeName<ParseDisabledMode, GetDisabledModeName, &ProjectSettings::disabledMode>("disabled-mode", "Disabled sprites: placeholder (kept in the data with their size, drawn from a magenta pixel) or remove"),
            MakeInteger<&ProjectSettings::extrude>("extrude", "Pixels the edge of each sprite is repeated outwards", 0, kMaxExtrude),
            MakeInteger<&ProjectSettings::pack, &PackSettings::borderPadding>("border-padding", "Pixels between the sprites and the edge of the atlas", 0)
        };
    }

    const Setting *FindSetting(const std::string_view key) noexcept
    {
        const auto found {std::ranges::find(kSettings, key, &Setting::key)};
        return found == kSettings.end() ? nullptr : &*found;
    }

    std::span<const Setting> GetSettings() noexcept
    {
        return kSettings;
    }

    std::expected<void, std::string> ApplySetting(const Setting &setting, ProjectSettings &settings, const SettingValue &value)
    {
        if (const auto *const number {std::get_if<int>(&value)}; number && (*number < setting.min || *number > setting.max))
        {
            return std::unexpected(DescribeRange(setting));
        }

        return setting.assign(settings, value);
    }
}
