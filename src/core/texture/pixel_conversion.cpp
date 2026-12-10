#include "core/texture/texture.hpp"

namespace pixelpack
{
    namespace
    {
        constexpr auto kRoundingBias {127};
        constexpr auto kMax4Bits {15};
        constexpr auto kMax5Bits {31};
        constexpr auto kMax6Bits {63};
        constexpr auto kAlphaCutoff {128};
        constexpr auto kLumaRed {299};
        constexpr auto kLumaGreen {587};
        constexpr auto kLumaBlue {114};
        constexpr auto kLumaScale {1000};

        [[nodiscard]] std::uint8_t Quantize(const std::uint8_t value, const int maxLevel) noexcept
        {
            const auto level {(value * maxLevel + kRoundingBias) / 255};
            return static_cast<std::uint8_t>((level * 255 + maxLevel / 2) / maxLevel);
        }

        [[nodiscard]] std::uint8_t ComputeLuma(const std::uint8_t *const rgba) noexcept
        {
            return static_cast<std::uint8_t>((kLumaRed * rgba[0] + kLumaGreen * rgba[1] + kLumaBlue * rgba[2] + kLumaScale / 2) / kLumaScale);
        }

        void QuantizeChannels(const std::span<std::uint8_t> channels, const int maxLevel) noexcept
        {
            std::ranges::transform(channels, channels.begin(), [maxLevel](const std::uint8_t channel)
            {
                return Quantize(channel, maxLevel);
            });
        }

        void SetOpaque(std::uint8_t *const rgba) noexcept
        {
            rgba[kAlphaChannel] = 255;
        }

        void ConvertToRgba4444(std::uint8_t *const rgba) noexcept
        {
            QuantizeChannels({rgba, kChannelCount}, kMax4Bits);
        }

        void ConvertToRgba5551(std::uint8_t *const rgba) noexcept
        {
            QuantizeChannels({rgba, kColorChannelCount}, kMax5Bits);
            rgba[kAlphaChannel] = rgba[kAlphaChannel] >= kAlphaCutoff ? 255 : 0;
        }

        void ConvertToRgb565(std::uint8_t *const rgba) noexcept
        {
            rgba[0] = Quantize(rgba[0], kMax5Bits);
            rgba[1] = Quantize(rgba[1], kMax6Bits);
            rgba[2] = Quantize(rgba[2], kMax5Bits);
            SetOpaque(rgba);
        }

        void ConvertToGrayAlpha(std::uint8_t *const rgba) noexcept
        {
            std::fill_n(rgba, kColorChannelCount, ComputeLuma(rgba));
        }

        void ConvertToGray(std::uint8_t *const rgba) noexcept
        {
            ConvertToGrayAlpha(rgba);
            SetOpaque(rgba);
        }

        void ConvertToAlpha(std::uint8_t *const rgba) noexcept
        {
            std::fill_n(rgba, kColorChannelCount, 255);
        }

        void ConvertPixel(std::uint8_t *const rgba, const PixelFormat pixel) noexcept
        {
            switch (pixel)
            {
            case PixelFormat::rgba8888: return;
            case PixelFormat::rgba4444: return ConvertToRgba4444(rgba);
            case PixelFormat::rgba5551: return ConvertToRgba5551(rgba);
            case PixelFormat::rgb888: return SetOpaque(rgba);
            case PixelFormat::rgb565: return ConvertToRgb565(rgba);
            case PixelFormat::grayAlpha: return ConvertToGrayAlpha(rgba);
            case PixelFormat::gray: return ConvertToGray(rgba);
            case PixelFormat::alpha: return ConvertToAlpha(rgba);
            }
        }

        void BleedColors(Image &image)
        {
            const auto count {ComputePixelOffset(image.w, 0, image.h) / kChannelCount};
            std::vector<bool> filled(count, false);
            std::vector<std::size_t> queue {};

            for (std::size_t idx {0}; idx < count; ++idx)
            {
                filled[idx] = image.pixels[idx * kChannelCount + kAlphaChannel] > 0;

                if (filled[idx])
                {
                    queue.push_back(idx);
                }
            }

            const auto w {static_cast<std::size_t>(image.w)};

            for (std::size_t head {0}; head < queue.size(); ++head)
            {
                const auto idx {queue[head]};
                const auto x {idx % w};
                const std::array<std::size_t, 4> neighbors
                {
                    x > 0 ? idx - 1 : count,
                    x + 1 < w ? idx + 1 : count,
                    idx >= w ? idx - w : count,
                    idx + w < count ? idx + w : count
                };

                for (const auto next : neighbors)
                {
                    if (next >= count || filled[next])
                    {
                        continue;
                    }

                    std::copy_n(image.pixels.begin() + static_cast<std::ptrdiff_t>(idx * kChannelCount), kColorChannelCount, image.pixels.begin() + static_cast<std::ptrdiff_t>(next * kChannelCount));
                    filled[next] = true;
                    queue.push_back(next);
                }
            }
        }
    }

    void ApplyTransparency(Image &image, const Transparency transparency)
    {
        if (transparency == Transparency::bleed)
        {
            BleedColors(image);
            return;
        }

        if (transparency == Transparency::keep)
        {
            return;
        }

        for (std::size_t idx {0}; idx < image.pixels.size(); idx += kChannelCount)
        {
            auto *const rgba {image.pixels.data() + idx};

            if (transparency == Transparency::clear && rgba[kAlphaChannel] == 0)
            {
                std::fill_n(rgba, kColorChannelCount, 0);
            }
            else if (transparency == Transparency::premultiply)
            {
                std::ranges::transform(std::span {rgba, kColorChannelCount}, rgba, [alpha = rgba[kAlphaChannel]](const std::uint8_t channel)
                {
                    return static_cast<std::uint8_t>((channel * alpha + kRoundingBias) / 255);
                });
            }
        }
    }

    void ConvertPixels(Image &image, const PixelFormat pixel)
    {
        for (std::size_t idx {0}; idx < image.pixels.size(); idx += kChannelCount)
        {
            ConvertPixel(image.pixels.data() + idx, pixel);
        }
    }
}
