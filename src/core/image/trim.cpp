#include "core/image/trim.hpp"

namespace pixelpack
{
    namespace
    {
        struct OpaqueBounds
        {
            int minX {0};
            int minY {0};
            int maxX {0};
            int maxY {0};
        };

        [[nodiscard]] OpaqueBounds FindOpaqueBounds(const Image &image, const int threshold) noexcept
        {
            OpaqueBounds bounds {.minX = image.w, .minY = image.h, .maxX = -1, .maxY = -1};

            for (int y {0}; y < image.h; ++y)
            {
                for (int x {0}; x < image.w; ++x)
                {
                    if (image.pixels[ComputePixelOffset(image.w, x, y) + kAlphaChannel] >= threshold)
                    {
                        bounds = {.minX = std::min(bounds.minX, x), .minY = std::min(bounds.minY, y), .maxX = std::max(bounds.maxX, x), .maxY = std::max(bounds.maxY, y)};
                    }
                }
            }

            return bounds.maxX < 0 ? OpaqueBounds {} : bounds;
        }
    }

    Trimmed TrimImage(const Image &image, const int margin, const int threshold)
    {
        const auto bounds {FindOpaqueBounds(image, threshold)};
        const auto left {std::max(0, bounds.minX - margin)};
        const auto top {std::max(0, bounds.minY - margin)};
        const auto right {std::min(image.w, bounds.maxX + 1 + margin)};
        const auto bottom {std::min(image.h, bounds.maxY + 1 + margin)};

        Trimmed result {.image = {.w = right - left, .h = bottom - top}, .offset = {.x = left, .y = top}};
        result.image.pixels.resize(ComputePixelOffset(result.image.w, 0, result.image.h));

        for (int y {0}; y < result.image.h; ++y)
        {
            const auto *const row {image.pixels.data() + ComputePixelOffset(image.w, left, top + y)};
            std::copy_n(row, result.image.w * kChannelCount, result.image.pixels.data() + ComputePixelOffset(result.image.w, 0, y));
        }

        return result;
    }

    std::string_view GetTrimModeName(const TrimMode mode) noexcept
    {
        return FindOption(kTrimModes, mode).name;
    }

    std::expected<TrimMode, std::string> ParseTrimMode(const std::string_view name)
    {
        return ParseOption(kTrimModes, name, "trim mode");
    }

    std::expected<void, std::string> ValidateTrim(const TrimSettings &settings)
    {
        if (settings.margin < kMinTrimMargin || settings.margin > kMaxTrimMargin)
        {
            return std::unexpected(std::format("the trim margin must be between {} and {}", kMinTrimMargin, kMaxTrimMargin));
        }

        if (settings.threshold < kMinThreshold || settings.threshold > kMaxThreshold)
        {
            return std::unexpected(std::format("the transparency threshold must be between {} and {}", kMinThreshold, kMaxThreshold));
        }

        return {};
    }
}
