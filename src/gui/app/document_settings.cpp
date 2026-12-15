#include "gui/app/document.hpp"
#include "core/utf8.hpp"
#include <format>
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        constexpr auto kDefaultSpriteScale {1.0};

        [[nodiscard]] std::string DescribeDisabled(const std::span<const std::filesystem::path> targets, const bool isDisabled)
        {
            const auto *const verb {isDisabled ? "Disabled" : "Enabled"};

            return targets.size() == 1
                ? std::format("{} {}", verb, ConvertToUtf8(targets.front().filename()))
                : std::format("{} {} items", verb, targets.size());
        }
    }

    void Document::SetPacking(const PackSettings &pack)
    {
        settings.pack = pack;
        MarkEdited(true);
    }

    void Document::SetTexture(const TextureSettings &texture)
    {
        const auto shouldRepack {texture.pixel != settings.texture.pixel || texture.transparency != settings.texture.transparency};
        settings.texture = texture;
        MarkEdited(shouldRepack);
    }

    void Document::SetScaling(const int percent, const ScaleMode mode)
    {
        settings.scale = percent;
        settings.scaleMode = mode;
        MarkEdited(true);
    }

    void Document::SetStacking(const StackSettings &stack)
    {
        settings.stack = stack;
        MarkEdited(true);
    }

    void Document::SetTrimming(const TrimSettings &trim, const int extrude)
    {
        settings.trim = trim;
        settings.extrude = extrude;
        MarkEdited(true);
    }

    void Document::SetLayout(const JsonLayout value)
    {
        settings.layout = value;
        MarkEdited(false);
    }

    void Document::SetDataFormat(const DataFormat format)
    {
        settings.dataFormat = format;
        MarkEdited(true);
    }

    void Document::SetSpriteScale(const std::span<const std::filesystem::path> targets, const double scale)
    {
        auto &scales {settings.spriteScales};

        for (const auto &target : targets)
        {
            const auto key {MakeSpriteKey(target)};

            scales.erase(key);

            const auto inherited {FindSpriteRule(scales, key)};
            const auto inheritedScale {inherited == scales.end() ? kDefaultSpriteScale : inherited->second};

            if (scale != inheritedScale)
            {
                scales.emplace(key, scale);
            }
        }

        MarkEdited(true);
    }

    void Document::SetSpriteSlice(const std::span<const std::filesystem::path> targets, const std::optional<NineSlice> &slice)
    {
        auto &slices {settings.spriteSlices};

        for (const auto &target : targets)
        {
            const auto key {MakeSpriteKey(target)};

            slices.erase(key);

            if (slice != FindNineSlice(slices, key))
            {
                slices.emplace(key, slice);
            }
        }

        MarkEdited(true);
    }

    bool Document::CanUndoDisabled() const noexcept
    {
        return disabledUndo.has_value();
    }

    void Document::SetSpriteDisabled(const std::span<const std::filesystem::path> targets, const bool isDisabled)
    {
        auto previous {settings.disabledSprites};
        auto &disabled {settings.disabledSprites};

        for (const auto &target : targets)
        {
            const auto key {MakeSpriteKey(target)};

            disabled.erase(key);

            if (isDisabled != IsSpriteDisabled(disabled, key))
            {
                disabled.emplace(key, isDisabled);
            }
        }

        MarkEdited(true);
        SetStatus(DescribeDisabled(targets, isDisabled), false);
        disabledUndo = std::move(previous);
    }

    void Document::SetDisabledMode(const DisabledMode mode)
    {
        settings.disabledMode = mode;
        MarkEdited(true);
    }

    void Document::UndoDisabled()
    {
        if (!disabledUndo)
        {
            return;
        }

        settings.disabledSprites = *std::exchange(disabledUndo, std::nullopt);
        status = Status {};
        MarkEdited(true);
    }
}
