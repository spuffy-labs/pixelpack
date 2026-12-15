#pragma once

#include "core/exporter/data_format.hpp"
#include "core/exporter/json_export.hpp"
#include "core/geometry.hpp"
#include "core/image/nine_slice.hpp"
#include "core/image/scale.hpp"
#include "core/image/trim.hpp"
#include "core/option.hpp"
#include "core/packing/packer.hpp"
#include "core/packing/stacking.hpp"
#include "core/texture/texture.hpp"
#include <array>
#include <expected>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace pixelpack
{
    enum class DisabledMode
    {
        placeholder,
        remove
    };

    inline constexpr auto kMinSpriteScale {0.01};
    inline constexpr auto kMaxSpriteScale {1.0};
    inline constexpr std::string_view kProjectExtension {".pixp"};

    inline constexpr std::array kDisabledModes
    {
        Option<DisabledMode> {DisabledMode::placeholder, "placeholder", "Magenta placeholder", "Disabled sprites keep their frame and their size, drawn from a magenta pixel, so the game still finds them"},
        Option<DisabledMode> {DisabledMode::remove, "remove", "Remove", "Disabled sprites are left out of the atlas and of the data file"}
    };

    using SpriteScales = std::map<std::filesystem::path, double>;
    using SpriteSlices = std::map<std::filesystem::path, std::optional<NineSlice>>;
    using DisabledSprites = std::map<std::filesystem::path, bool>;

    struct ProjectSettings
    {
        int scale {kMaxScale};
        int extrude {0};
        PackSettings pack {};
        TextureSettings texture {};
        ScaleMode scaleMode {ScaleMode::bilinear};
        StackSettings stack {};
        TrimSettings trim {};
        JsonLayout layout {JsonLayout::array};
        DataFormat dataFormat {DataFormat::json};
        DisabledMode disabledMode {DisabledMode::placeholder};
        std::vector<std::filesystem::path> smartFolders {};
        SpriteScales spriteScales {};
        SpriteSlices spriteSlices {};
        DisabledSprites disabledSprites {};
        std::filesystem::path output {};
    };

    [[nodiscard]] bool IsSpriteDisabled(const DisabledSprites &disabled, const std::filesystem::path &path);
    [[nodiscard]] Size ComputePackedSize(const ProjectSettings &settings, const std::filesystem::path &path, const int w, const int h);
    [[nodiscard]] TrimMode GetEffectiveTrimMode(const ProjectSettings &settings) noexcept;
    [[nodiscard]] ProjectSettings LimitToDataFormat(const ProjectSettings &settings);
    [[nodiscard]] std::string_view GetDisabledModeName(const DisabledMode mode) noexcept;
    [[nodiscard]] std::filesystem::path MakeSpriteKey(const std::filesystem::path &path);
    [[nodiscard]] std::filesystem::path MakeDefaultOutput(const std::filesystem::path &projectPath);
    [[nodiscard]] std::filesystem::path MoveProjectOutput(const std::filesystem::path &output, const std::optional<std::filesystem::path> &previousPath, const std::filesystem::path &target);
    [[nodiscard]] std::optional<NineSlice> FindNineSlice(const SpriteSlices &slices, const std::filesystem::path &path);
    [[nodiscard]] std::expected<DisabledMode, std::string> ParseDisabledMode(const std::string_view name);
    [[nodiscard]] std::expected<void, std::string> ValidateSpriteScale(const double scale);
    [[nodiscard]] std::expected<ProjectSettings, std::string> LoadProject(const std::filesystem::path &path);
    [[nodiscard]] std::expected<void, std::string> SaveProject(const std::filesystem::path &path, const ProjectSettings &settings);

    template <typename T>
    [[nodiscard]] std::map<std::filesystem::path, T>::const_iterator FindSpriteRule(const std::map<std::filesystem::path, T> &rules, const std::filesystem::path &path);
}

#include "core/project/project.tpp"
