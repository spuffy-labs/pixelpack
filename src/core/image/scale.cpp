#include "core/image/scale.hpp"
#include <cmath>
#include <numbers>
#include <utility>

namespace pixelpack
{
    namespace
    {
        constexpr auto kFullPercent {100};
        constexpr auto kBoxSupport {0.5};
        constexpr auto kLanczosLobes {3.0};
        constexpr auto kCatmullRomBlur {0.0};
        constexpr auto kCatmullRomRinging {0.5};
        constexpr auto kMitchellBlur {1.0 / 3.0};
        constexpr auto kMitchellRinging {1.0 / 3.0};

        struct Kernel
        {
            double support {0.0};
            double (*weight)(const double) {nullptr};
        };

        struct Taps
        {
            int first {0};
            std::vector<float> weights {};
        };

        [[nodiscard]] std::uint8_t ConvertToByte(const float value) noexcept
        {
            return static_cast<std::uint8_t>(std::clamp(std::lround(value), 0L, 255L));
        }

        [[nodiscard]] double ComputeBoxWeight(const double x) noexcept
        {
            const auto distance {std::abs(x)};

            return distance < kBoxSupport
                ? 1.0
                : distance == kBoxSupport ? 0.5 : 0.0;
        }

        [[nodiscard]] double ComputeTriangleWeight(const double x) noexcept
        {
            return std::max(0.0, 1.0 - std::abs(x));
        }

        [[nodiscard]] double ComputeCubicWeight(const double x, const double blur, const double ringing) noexcept
        {
            const auto distance {std::abs(x)};

            if (distance < 1.0)
            {
                return ((12.0 - 9.0 * blur - 6.0 * ringing) * distance * distance * distance + (-18.0 + 12.0 * blur + 6.0 * ringing) * distance * distance + (6.0 - 2.0 * blur)) / 6.0;
            }

            if (distance < 2.0)
            {
                return ((-blur - 6.0 * ringing) * distance * distance * distance + (6.0 * blur + 30.0 * ringing) * distance * distance + (-12.0 * blur - 48.0 * ringing) * distance + (8.0 * blur + 24.0 * ringing)) / 6.0;
            }

            return 0.0;
        }

        [[nodiscard]] double ComputeCatmullRomWeight(const double x) noexcept
        {
            return ComputeCubicWeight(x, kCatmullRomBlur, kCatmullRomRinging);
        }

        [[nodiscard]] double ComputeMitchellWeight(const double x) noexcept
        {
            return ComputeCubicWeight(x, kMitchellBlur, kMitchellRinging);
        }

        [[nodiscard]] double ComputeSinc(const double x) noexcept
        {
            return x == 0.0 ? 1.0 : std::sin(std::numbers::pi * x) / (std::numbers::pi * x);
        }

        [[nodiscard]] double ComputeLanczosWeight(const double x) noexcept
        {
            return std::abs(x) < kLanczosLobes ? ComputeSinc(x) * ComputeSinc(x / kLanczosLobes) : 0.0;
        }

        [[nodiscard]] Kernel GetKernel(const ScaleMode mode) noexcept
        {
            switch (mode)
            {
            case ScaleMode::box: return {.support = kBoxSupport, .weight = ComputeBoxWeight};
            case ScaleMode::bicubic: return {.support = 2.0, .weight = ComputeCatmullRomWeight};
            case ScaleMode::mitchell: return {.support = 2.0, .weight = ComputeMitchellWeight};
            case ScaleMode::lanczos: return {.support = kLanczosLobes, .weight = ComputeLanczosWeight};
            case ScaleMode::nearest: return {.support = 1.0, .weight = ComputeTriangleWeight};
            case ScaleMode::bilinear: return {.support = 1.0, .weight = ComputeTriangleWeight};
            }

            std::unreachable();
        }

        [[nodiscard]] Taps MakeNearestTaps(const int target, const double ratio, const int sourceLength)
        {
            return {.first = std::min(sourceLength - 1, static_cast<int>(std::floor((target + 0.5) * ratio))), .weights = {1.0F}};
        }

        [[nodiscard]] Taps MakeFilteredTaps(const double center, const Kernel &kernel, const double filterScale, const int sourceLength)
        {
            const auto support {kernel.support * filterScale};
            const auto last {std::min(sourceLength - 1, static_cast<int>(std::ceil(center + support)))};
            Taps taps {.first = std::max(0, static_cast<int>(std::floor(center - support)))};
            auto sum {0.0};

            for (int source {taps.first}; source <= last; ++source)
            {
                const auto weight {kernel.weight((source - center) / filterScale)};

                taps.weights.push_back(static_cast<float>(weight));
                sum += weight;
            }

            if (sum == 0.0)
            {
                return {.first = std::clamp(static_cast<int>(std::lround(center)), 0, sourceLength - 1), .weights = {1.0F}};
            }

            const auto Normalize = [sum](const float weight)
            {
                return static_cast<float>(weight / sum);
            };

            std::ranges::transform(taps.weights, taps.weights.begin(), Normalize);
            return taps;
        }

        [[nodiscard]] Image Unpremultiply(const std::vector<float> &resampled, const int w, const int h)
        {
            Image result {.w = w, .h = h, .pixels = std::vector<std::uint8_t>(resampled.size())};

            for (std::size_t idx {0}; idx < resampled.size(); idx += kChannelCount)
            {
                const auto alpha {std::clamp(resampled[idx + kAlphaChannel], 0.0F, 255.0F)};
                const auto alphaByte {ConvertToByte(alpha)};

                for (std::size_t channel {0}; channel < kColorChannelCount; ++channel)
                {
                    result.pixels[idx + channel] = alphaByte == 0 ? std::uint8_t {0} : ConvertToByte(resampled[idx + channel] * 255.0F / alpha);
                }

                result.pixels[idx + kAlphaChannel] = alphaByte;
            }

            return result;
        }

        [[nodiscard]] std::vector<Taps> BuildTaps(const int sourceLength, const int targetLength, const ScaleMode mode)
        {
            const auto ratio {static_cast<double>(sourceLength) / targetLength};
            const auto kernel {GetKernel(mode)};
            const auto filterScale {std::max(1.0, ratio)};
            std::vector<Taps> taps {};

            for (int target {0}; target < targetLength; ++target)
            {
                const auto center {(target + 0.5) * ratio - 0.5};

                taps.push_back(mode == ScaleMode::nearest ? MakeNearestTaps(target, ratio, sourceLength) : MakeFilteredTaps(center, kernel, filterScale, sourceLength));
            }

            return taps;
        }

        [[nodiscard]] std::vector<float> ResampleColumns(const std::vector<float> &source, const int w, const std::vector<Taps> &taps)
        {
            const auto targetH {static_cast<int>(taps.size())};
            std::vector<float> result(static_cast<std::size_t>(w) * targetH * kChannelCount, 0.0F);

            for (int y {0}; y < targetH; ++y)
            {
                const auto &tap {taps[static_cast<std::size_t>(y)]};

                for (std::size_t idx {0}; idx < tap.weights.size(); ++idx)
                {
                    const auto *const row {source.data() + ComputePixelOffset(w, 0, tap.first + static_cast<int>(idx))};
                    auto *const target {result.data() + ComputePixelOffset(w, 0, y)};

                    for (std::size_t value {0}; value < static_cast<std::size_t>(w) * kChannelCount; ++value)
                    {
                        target[value] += row[value] * tap.weights[idx];
                    }
                }
            }

            return result;
        }

        [[nodiscard]] std::vector<float> Premultiply(const Image &image)
        {
            std::vector<float> premultiplied(image.pixels.size());

            for (std::size_t idx {0}; idx < image.pixels.size(); idx += kChannelCount)
            {
                const auto alpha {image.pixels[idx + kAlphaChannel]};

                for (std::size_t channel {0}; channel < kColorChannelCount; ++channel)
                {
                    premultiplied[idx + channel] = static_cast<float>(image.pixels[idx + channel] * alpha) / 255.0F;
                }

                premultiplied[idx + kAlphaChannel] = alpha;
            }

            return premultiplied;
        }

        void AddWeightedPixel(float *const target, const float *const pixel, const float weight) noexcept
        {
            for (int channel {0}; channel < kChannelCount; ++channel)
            {
                target[channel] += pixel[channel] * weight;
            }
        }

        [[nodiscard]] std::vector<float> ResampleRows(const std::vector<float> &source, const int sourceW, const int h, const std::vector<Taps> &taps)
        {
            const auto targetW {static_cast<int>(taps.size())};
            std::vector<float> result(static_cast<std::size_t>(targetW) * h * kChannelCount, 0.0F);

            for (int y {0}; y < h; ++y)
            {
                for (int x {0}; x < targetW; ++x)
                {
                    const auto &tap {taps[static_cast<std::size_t>(x)]};
                    auto *const target {result.data() + ComputePixelOffset(targetW, x, y)};

                    for (std::size_t idx {0}; idx < tap.weights.size(); ++idx)
                    {
                        AddWeightedPixel(target, source.data() + ComputePixelOffset(sourceW, tap.first + static_cast<int>(idx), y), tap.weights[idx]);
                    }
                }
            }

            return result;
        }
    }

    int ComputeScaledLength(const int length, const int percent, const double factor) noexcept
    {
        return std::max(1, static_cast<int>(std::lround(length * percent * factor / kFullPercent)));
    }

    Image ScaleImage(const Image &image, const int percent, const ScaleMode mode, const double factor)
    {
        if (percent == kFullPercent && factor == 1.0)
        {
            return image;
        }

        const auto targetW {ComputeScaledLength(image.w, percent, factor)};
        const auto targetH {ComputeScaledLength(image.h, percent, factor)};
        const auto horizontal {ResampleRows(Premultiply(image), image.w, image.h, BuildTaps(image.w, targetW, mode))};
        const auto resampled {ResampleColumns(horizontal, targetW, BuildTaps(image.h, targetH, mode))};

        return Unpremultiply(resampled, targetW, targetH);
    }

    std::string_view GetScaleModeName(const ScaleMode mode) noexcept
    {
        return FindOption(kScaleModes, mode).name;
    }

    std::expected<ScaleMode, std::string> ParseScaleMode(const std::string_view name)
    {
        return ParseOption(kScaleModes, name, "scale mode");
    }
}
