#include "core/texture/texture.hpp"
#include "core/utf8.hpp"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBI_WRITE_NO_STDIO
#include <stb/stb_image_write.h>
#include <fstream>
#include <utility>

namespace pixelpack
{
    namespace
    {
        constexpr std::array kRgba {0, 1, 2, 3};
        constexpr std::array kRgb {0, 1, 2};
        constexpr std::array kGrayAlpha {0, 3};
        constexpr std::array kGray {0};
        constexpr std::array kAlpha {3};
        constexpr auto kPngEffortBase {5};

        [[nodiscard]] std::span<const int> GetChannels(const PixelFormat pixel) noexcept
        {
            switch (pixel)
            {
            case PixelFormat::rgb888: return kRgb;
            case PixelFormat::rgb565: return kRgb;
            case PixelFormat::grayAlpha: return kGrayAlpha;
            case PixelFormat::gray: return kGray;
            case PixelFormat::alpha: return kAlpha;
            case PixelFormat::rgba8888: return kRgba;
            case PixelFormat::rgba4444: return kRgba;
            case PixelFormat::rgba5551: return kRgba;
            }

            std::unreachable();
        }

        [[nodiscard]] std::vector<std::uint8_t> PackChannels(const Image &image, const std::span<const int> channels)
        {
            std::vector<std::uint8_t> packed {};
            packed.reserve(ComputePixelOffset(image.w, 0, image.h) / kChannelCount * channels.size());

            for (std::size_t idx {0}; idx < image.pixels.size(); idx += kChannelCount)
            {
                for (const auto channel : channels)
                {
                    packed.push_back(image.pixels[idx + static_cast<std::size_t>(channel)]);
                }
            }

            return packed;
        }

        void AppendBytes(void *const context, void *const data, const int size)
        {
            auto *const output {static_cast<std::vector<std::uint8_t> *>(context)};
            const auto *const begin {static_cast<const std::uint8_t *>(data)};
            output->insert(output->end(), begin, begin + size);
        }

        [[nodiscard]] int EncodeWithStb(std::vector<std::uint8_t> &bytes, const Image &image, const TextureSettings &settings, const int count, const std::uint8_t *const data)
        {
            switch (settings.format)
            {
            case TextureFormat::png:
                stbi_write_png_compression_level = kPngEffortBase + settings.compression;
                return stbi_write_png_to_func(AppendBytes, &bytes, image.w, image.h, count, data, image.w * count);
            case TextureFormat::jpeg:
                return stbi_write_jpg_to_func(AppendBytes, &bytes, image.w, image.h, count, data, settings.compression);
            case TextureFormat::bmp:
                return stbi_write_bmp_to_func(AppendBytes, &bytes, image.w, image.h, count, data);
            case TextureFormat::tga:
                return stbi_write_tga_to_func(AppendBytes, &bytes, image.w, image.h, count, data);
            }

            std::unreachable();
        }
    }

    int GetBytesPerPixel(const PixelFormat pixel) noexcept
    {
        switch (pixel)
        {
        case PixelFormat::rgba4444: return 2;
        case PixelFormat::rgba5551: return 2;
        case PixelFormat::rgb565: return 2;
        case PixelFormat::rgba8888: return 4;
        case PixelFormat::rgb888: return 3;
        case PixelFormat::grayAlpha: return 2;
        case PixelFormat::gray: return 1;
        case PixelFormat::alpha: return 1;
        }

        std::unreachable();
    }

    bool IsSupported(const TextureFormat format, const PixelFormat pixel) noexcept
    {
        const auto count {GetChannels(pixel).size()};

        switch (format)
        {
        case TextureFormat::jpeg: return count == 1 || count == 3;
        case TextureFormat::bmp: return count != 2;
        case TextureFormat::png: return true;
        case TextureFormat::tga: return true;
        }

        std::unreachable();
    }

    TextureSettings ChangeTextureFormat(TextureSettings settings, const TextureFormat format) noexcept
    {
        const auto IsOptionSupported = [format](const auto &option)
        {
            return IsSupported(format, option.value);
        };

        const auto range {FindCompressionRange(format)};
        const auto supported {std::ranges::find_if(kPixelFormats, IsOptionSupported)};

        settings.format = format;
        settings.compression = range ? range->defaultValue : 0;
        settings.pixel = IsSupported(format, settings.pixel) ? settings.pixel : supported->value;
        return settings;
    }

    const char *GetPixelFormatLabel(const PixelFormat pixel) noexcept
    {
        return FindOption(kPixelFormats, pixel).label;
    }

    std::string_view GetTextureFormatName(const TextureFormat format) noexcept
    {
        return FindOption(kTextureFormats, format).name;
    }

    std::string_view GetPixelFormatName(const PixelFormat pixel) noexcept
    {
        return FindOption(kPixelFormats, pixel).name;
    }

    std::string_view GetTransparencyName(const Transparency transparency) noexcept
    {
        return FindOption(kTransparencies, transparency).name;
    }

    std::string_view GetExtension(const TextureFormat format) noexcept
    {
        switch (format)
        {
        case TextureFormat::jpeg: return ".jpg";
        case TextureFormat::bmp: return ".bmp";
        case TextureFormat::tga: return ".tga";
        case TextureFormat::png: return ".png";
        }

        std::unreachable();
    }

    std::optional<CompressionRange> FindCompressionRange(const TextureFormat format) noexcept
    {
        switch (format)
        {
        case TextureFormat::png: return CompressionRange {.min = 0, .max = 9, .defaultValue = 6, .label = "Compression level", .hint = "0 is the fastest, 9 gives the smallest file"};
        case TextureFormat::jpeg: return CompressionRange {.min = 1, .max = 100, .defaultValue = 90, .label = "Quality", .hint = "Higher means better quality and a bigger file"};
        case TextureFormat::bmp: return std::nullopt;
        case TextureFormat::tga: return std::nullopt;
        }

        std::unreachable();
    }

    std::expected<TextureFormat, std::string> ParseTextureFormat(const std::string_view name)
    {
        return ParseOption(kTextureFormats, name, "texture format");
    }

    std::expected<PixelFormat, std::string> ParsePixelFormat(const std::string_view name)
    {
        return ParseOption(kPixelFormats, name, "pixel format");
    }

    std::expected<Transparency, std::string> ParseTransparency(const std::string_view name)
    {
        return ParseOption(kTransparencies, name, "transparency");
    }

    std::expected<void, std::string> ValidateTexture(const TextureSettings &settings)
    {
        if (!IsSupported(settings.format, settings.pixel))
        {
            return std::unexpected(std::format("{} textures cannot use the {} pixel format", GetTextureFormatName(settings.format), GetPixelFormatName(settings.pixel)));
        }

        const auto range {FindCompressionRange(settings.format)};

        if (range && (settings.compression < range->min || settings.compression > range->max))
        {
            return std::unexpected(std::format("compression must be between {} and {} for {} textures", range->min, range->max, GetTextureFormatName(settings.format)));
        }

        return {};
    }

    std::expected<std::vector<std::uint8_t>, std::string> EncodeTexture(const Image &image, const TextureSettings &settings)
    {
        if (const auto valid {ValidateTexture(settings)}; !valid)
        {
            return std::unexpected(valid.error());
        }

        const auto channels {GetChannels(settings.pixel)};
        const auto count {static_cast<int>(channels.size())};
        const auto packed {count == kChannelCount ? std::vector<std::uint8_t> {} : PackChannels(image, channels)};
        const auto *const data {count == kChannelCount ? image.pixels.data() : packed.data()};
        std::vector<std::uint8_t> bytes {};

        if (!EncodeWithStb(bytes, image, settings, count, data))
        {
            return std::unexpected(std::format("cannot encode the {} texture", GetTextureFormatName(settings.format)));
        }

        return bytes;
    }

    std::expected<void, std::string> WriteTexture(const Image &image, const std::filesystem::path &path, const TextureSettings &settings)
    {
        const auto bytes {EncodeTexture(image, settings)};

        if (!bytes)
        {
            return std::unexpected(bytes.error());
        }

        std::ofstream file(path, std::ios::binary);

        if (!file)
        {
            return std::unexpected("cannot open " + ConvertToUtf8(path));
        }

        file.write(reinterpret_cast<const char *>(bytes->data()), std::ssize(*bytes));

        if (!file)
        {
            return std::unexpected("cannot write " + ConvertToUtf8(path));
        }

        return {};
    }
}
