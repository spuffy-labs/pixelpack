#pragma once

#include "core/image/image.hpp"
#include "core/option.hpp"
#include <array>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace pixelpack
{
    enum class TextureFormat
    {
        png,
        jpeg,
        bmp,
        tga
    };

    enum class PixelFormat
    {
        rgba8888,
        rgba4444,
        rgba5551,
        rgb888,
        rgb565,
        grayAlpha,
        gray,
        alpha
    };

    enum class Transparency
    {
        keep,
        clear,
        bleed,
        premultiply
    };

    inline constexpr std::array kTextureFormats
    {
        Option<TextureFormat> {TextureFormat::png, "png", "PNG", "Lossless, supports transparency"},
        Option<TextureFormat> {TextureFormat::jpeg, "jpeg", "JPEG", "Lossy and small, no transparency"},
        Option<TextureFormat> {TextureFormat::bmp, "bmp", "BMP", "Uncompressed, big files"},
        Option<TextureFormat> {TextureFormat::tga, "tga", "TGA", "Run-length compressed, common in game tools"}
    };

    inline constexpr std::array kPixelFormats
    {
        Option<PixelFormat> {PixelFormat::rgba8888, "rgba8888", "RGBA8888", "8 bits per channel, with alpha"},
        Option<PixelFormat> {PixelFormat::rgba4444, "rgba4444", "RGBA4444", "4 bits per channel, with alpha"},
        Option<PixelFormat> {PixelFormat::rgba5551, "rgba5551", "RGBA5551", "5 bits per color and a 1 bit alpha"},
        Option<PixelFormat> {PixelFormat::rgb888, "rgb888", "RGB888", "8 bits per color, no alpha"},
        Option<PixelFormat> {PixelFormat::rgb565, "rgb565", "RGB565", "5, 6 and 5 bits per color, no alpha"},
        Option<PixelFormat> {PixelFormat::grayAlpha, "gray-alpha", "Grayscale + alpha", "One gray channel and alpha"},
        Option<PixelFormat> {PixelFormat::gray, "gray", "Grayscale", "One gray channel, no alpha"},
        Option<PixelFormat> {PixelFormat::alpha, "alpha", "Alpha only", "Only the alpha channel, stored as gray"}
    };

    inline constexpr std::array kTransparencies
    {
        Option<Transparency> {Transparency::keep, "keep", "Keep", "Leave the pixels as they are"},
        Option<Transparency> {Transparency::clear, "clear", "Clear transparent pixels", "Set the color of fully transparent pixels to black"},
        Option<Transparency> {Transparency::bleed, "bleed", "Bleed colors", "Spread the edge colors into transparent pixels to avoid halos when scaling"},
        Option<Transparency> {Transparency::premultiply, "premultiply", "Premultiply alpha", "Multiply the colors by their alpha"}
    };

    struct TextureSettings
    {
        int compression {6};
        TextureFormat format {TextureFormat::png};
        PixelFormat pixel {PixelFormat::rgba8888};
        Transparency transparency {Transparency::keep};
    };

    struct CompressionRange
    {
        int min {0};
        int max {0};
        int defaultValue {0};
        const char *label {""};
        const char *hint {""};
    };

    [[nodiscard]] int GetBytesPerPixel(const PixelFormat pixel) noexcept;
    [[nodiscard]] bool IsSupported(const TextureFormat format, const PixelFormat pixel) noexcept;
    [[nodiscard]] TextureSettings ChangeTextureFormat(TextureSettings settings, const TextureFormat format) noexcept;
    [[nodiscard]] const char *GetPixelFormatLabel(const PixelFormat pixel) noexcept;
    [[nodiscard]] std::string_view GetTextureFormatName(const TextureFormat format) noexcept;
    [[nodiscard]] std::string_view GetPixelFormatName(const PixelFormat pixel) noexcept;
    [[nodiscard]] std::string_view GetTransparencyName(const Transparency transparency) noexcept;
    [[nodiscard]] std::string_view GetExtension(const TextureFormat format) noexcept;
    [[nodiscard]] std::optional<CompressionRange> FindCompressionRange(const TextureFormat format) noexcept;
    [[nodiscard]] std::expected<TextureFormat, std::string> ParseTextureFormat(const std::string_view name);
    [[nodiscard]] std::expected<PixelFormat, std::string> ParsePixelFormat(const std::string_view name);
    [[nodiscard]] std::expected<Transparency, std::string> ParseTransparency(const std::string_view name);
    [[nodiscard]] std::expected<void, std::string> ValidateTexture(const TextureSettings &settings);
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, std::string> EncodeTexture(const Image &image, const TextureSettings &settings);
    [[nodiscard]] std::expected<void, std::string> WriteTexture(const Image &image, const std::filesystem::path &path, const TextureSettings &settings = {});
    void ApplyTransparency(Image &image, const Transparency transparency);
    void ConvertPixels(Image &image, const PixelFormat pixel);
}
