#include "core/texture/texture.hpp"
#include "support/test_helpers.hpp"
#include <doctest/doctest.h>

namespace
{
    [[nodiscard]] pixelpack::Image MakePixel(const std::uint8_t red, const std::uint8_t green, const std::uint8_t blue, const std::uint8_t alpha)
    {
        return {.w = 1, .h = 1, .pixels = {red, green, blue, alpha}};
    }

    [[nodiscard]] pixelpack::Image MakeGradient()
    {
        auto image {pixelpack::test::MakeImage(16, 8, 0)};

        for (std::size_t idx {0}; idx < image.pixels.size(); ++idx)
        {
            image.pixels[idx] = static_cast<std::uint8_t>(idx * 7);
        }

        return image;
    }

    [[nodiscard]] pixelpack::TextureSettings MakeTextureSettings(const pixelpack::TextureFormat format, const pixelpack::PixelFormat pixel) noexcept
    {
        auto settings {pixelpack::ChangeTextureFormat({}, format)};
        settings.pixel = pixel;
        return settings;
    }
}

TEST_CASE("PNG textures round-trip every pixel")
{
    const auto image {MakeGradient()};
    const auto bytes {pixelpack::EncodeTexture(image, {})};

    REQUIRE(bytes.has_value());
    const auto decoded {pixelpack::DecodeImage(*bytes)};

    REQUIRE(decoded.has_value());
    CHECK(decoded->w == 16);
    CHECK(decoded->h == 8);
    CHECK(decoded->pixels == image.pixels);
}

TEST_CASE("Encoding is deterministic")
{
    const auto image {MakeGradient()};

    CHECK(*pixelpack::EncodeTexture(image, {}) == *pixelpack::EncodeTexture(image, {}));
}

TEST_CASE("Every PNG compression level is lossless")
{
    const auto image {MakeGradient()};

    for (auto level {0}; level <= 9; ++level)
    {
        pixelpack::TextureSettings settings {};
        settings.compression = level;

        const auto bytes {pixelpack::EncodeTexture(image, settings)};

        REQUIRE(bytes.has_value());
        CHECK(pixelpack::DecodeImage(*bytes)->pixels == image.pixels);
    }
}

TEST_CASE("Every supported texture and pixel format combination encodes and decodes")
{
    for (const auto &format : pixelpack::kTextureFormats)
    {
        for (const auto &pixel : pixelpack::kPixelFormats)
        {
            if (!pixelpack::IsSupported(format.value, pixel.value))
            {
                continue;
            }

            CAPTURE(format.name);
            CAPTURE(pixel.name);

            auto image {MakeGradient()};
            pixelpack::ConvertPixels(image, pixel.value);
            const auto bytes {pixelpack::EncodeTexture(image, MakeTextureSettings(format.value, pixel.value))};

            REQUIRE(bytes.has_value());

            const auto decoded {pixelpack::DecodeImage(*bytes)};

            REQUIRE(decoded.has_value());
            CHECK(decoded->w == 16);
            CHECK(decoded->h == 8);
        }
    }
}

TEST_CASE("JPEG and BMP reject pixel formats they cannot store")
{
    CHECK_FALSE(pixelpack::IsSupported(pixelpack::TextureFormat::jpeg, pixelpack::PixelFormat::rgba8888));
    CHECK_FALSE(pixelpack::IsSupported(pixelpack::TextureFormat::bmp, pixelpack::PixelFormat::grayAlpha));
    CHECK(pixelpack::IsSupported(pixelpack::TextureFormat::png, pixelpack::PixelFormat::grayAlpha));
    CHECK_FALSE(pixelpack::EncodeTexture(MakeGradient(), MakeTextureSettings(pixelpack::TextureFormat::jpeg, pixelpack::PixelFormat::rgba8888)).has_value());
}

TEST_CASE("Validate checks the compression range")
{
    pixelpack::TextureSettings settings {};

    settings.compression = 10;
    CHECK_FALSE(pixelpack::ValidateTexture(settings).has_value());

    settings.compression = 9;
    CHECK(pixelpack::ValidateTexture(settings).has_value());

    settings.format = pixelpack::TextureFormat::bmp;
    settings.compression = 1000;
    CHECK(pixelpack::ValidateTexture(settings).has_value());
}

TEST_CASE("WithFormat resets the compression and keeps a pixel format the format supports")
{
    pixelpack::TextureSettings settings {};
    settings.pixel = pixelpack::PixelFormat::rgb565;

    const auto jpeg {pixelpack::ChangeTextureFormat(settings, pixelpack::TextureFormat::jpeg)};

    CHECK(jpeg.compression == 90);
    CHECK(jpeg.pixel == pixelpack::PixelFormat::rgb565);
    CHECK(pixelpack::ChangeTextureFormat(jpeg, pixelpack::TextureFormat::png).compression == 6);
    CHECK(pixelpack::ChangeTextureFormat({}, pixelpack::TextureFormat::jpeg).pixel == pixelpack::PixelFormat::rgb888);
    CHECK_FALSE(pixelpack::FindCompressionRange(pixelpack::TextureFormat::tga).has_value());
}

TEST_CASE("Names parse back to their values")
{
    for (const auto &option : pixelpack::kTextureFormats)
    {
        CHECK(pixelpack::ParseTextureFormat(option.name) == option.value);
    }

    for (const auto &option : pixelpack::kPixelFormats)
    {
        CHECK(pixelpack::ParsePixelFormat(option.name) == option.value);
    }

    for (const auto &option : pixelpack::kTransparencies)
    {
        CHECK(pixelpack::ParseTransparency(option.name) == option.value);
    }

    CHECK_FALSE(pixelpack::ParseTextureFormat("gif").has_value());
    CHECK_FALSE(pixelpack::ParsePixelFormat("rgb").has_value());
    CHECK_FALSE(pixelpack::ParseTransparency("none").has_value());
}

TEST_CASE("ConvertPixels reduces the precision of the pixels")
{
    auto image {MakePixel(200, 100, 50, 30)};
    pixelpack::ConvertPixels(image, pixelpack::PixelFormat::rgba4444);
    CHECK(image.pixels == std::vector<std::uint8_t> {204, 102, 51, 34});

    image = MakePixel(200, 100, 50, 30);
    pixelpack::ConvertPixels(image, pixelpack::PixelFormat::rgba5551);
    CHECK(image.pixels[3] == 0);

    image = MakePixel(255, 128, 0, 30);
    pixelpack::ConvertPixels(image, pixelpack::PixelFormat::rgb565);
    CHECK(image.pixels[0] == 255);
    CHECK(image.pixels[2] == 0);
    CHECK(image.pixels[3] == 255);

    image = MakePixel(200, 100, 50, 30);
    pixelpack::ConvertPixels(image, pixelpack::PixelFormat::rgb888);
    CHECK(image.pixels == std::vector<std::uint8_t> {200, 100, 50, 255});

    image = MakePixel(200, 100, 50, 30);
    pixelpack::ConvertPixels(image, pixelpack::PixelFormat::gray);
    CHECK(image.pixels[0] == image.pixels[1]);
    CHECK(image.pixels[1] == image.pixels[2]);
    CHECK(image.pixels[3] == 255);

    image = MakePixel(200, 100, 50, 30);
    pixelpack::ConvertPixels(image, pixelpack::PixelFormat::grayAlpha);
    CHECK(image.pixels[3] == 30);

    image = MakePixel(200, 100, 50, 30);
    pixelpack::ConvertPixels(image, pixelpack::PixelFormat::alpha);
    CHECK(image.pixels == std::vector<std::uint8_t> {255, 255, 255, 30});
}

TEST_CASE("ConvertPixels is idempotent")
{
    for (const auto &option : pixelpack::kPixelFormats)
    {
        auto once {MakeGradient()};
        pixelpack::ConvertPixels(once, option.value);
        auto twice {once};
        pixelpack::ConvertPixels(twice, option.value);

        CHECK(once.pixels == twice.pixels);
    }
}

TEST_CASE("Single channel pixel formats are stored with one channel")
{
    auto image {MakeGradient()};
    pixelpack::ConvertPixels(image, pixelpack::PixelFormat::gray);

    const auto gray {pixelpack::EncodeTexture(image, MakeTextureSettings(pixelpack::TextureFormat::png, pixelpack::PixelFormat::gray))};
    const auto color {pixelpack::EncodeTexture(image, MakeTextureSettings(pixelpack::TextureFormat::png, pixelpack::PixelFormat::rgba8888))};

    REQUIRE(gray.has_value());
    REQUIRE(color.has_value());
    CHECK(gray->size() < color->size());
    CHECK(pixelpack::DecodeImage(*gray)->pixels == image.pixels);
}

TEST_CASE("ApplyTransparency clears, keeps and premultiplies")
{
    auto image {MakePixel(10, 20, 30, 0)};
    pixelpack::ApplyTransparency(image, pixelpack::Transparency::keep);
    CHECK(image.pixels == std::vector<std::uint8_t> {10, 20, 30, 0});

    pixelpack::ApplyTransparency(image, pixelpack::Transparency::clear);
    CHECK(image.pixels == std::vector<std::uint8_t> {0, 0, 0, 0});

    image = MakePixel(200, 100, 50, 255);
    pixelpack::ApplyTransparency(image, pixelpack::Transparency::clear);
    CHECK(image.pixels == std::vector<std::uint8_t> {200, 100, 50, 255});

    image = MakePixel(200, 100, 50, 128);
    pixelpack::ApplyTransparency(image, pixelpack::Transparency::premultiply);
    CHECK(image.pixels == std::vector<std::uint8_t> {100, 50, 25, 128});
}

TEST_CASE("Bleed copies the nearest color into transparent pixels and keeps their alpha")
{
    pixelpack::Image image {.w = 4, .h = 1, .pixels = std::vector<std::uint8_t>(16, 0)};
    image.pixels[4] = 200;
    image.pixels[5] = 100;
    image.pixels[6] = 50;
    image.pixels[7] = 255;

    pixelpack::ApplyTransparency(image, pixelpack::Transparency::bleed);

    CHECK(image.pixels[0] == 200);
    CHECK(image.pixels[3] == 0);
    CHECK(image.pixels[8] == 200);
    CHECK(image.pixels[9] == 100);
    CHECK(image.pixels[11] == 0);
    CHECK(image.pixels[12] == 200);
    CHECK(image.pixels[15] == 0);
}

TEST_CASE("Bleed leaves an image without opaque pixels alone")
{
    auto image {pixelpack::test::MakeImage(3, 3, 0)};
    const auto before {image.pixels};

    pixelpack::ApplyTransparency(image, pixelpack::Transparency::bleed);

    CHECK(image.pixels == before);
}

TEST_CASE("WriteTexture reports an unwritable path")
{
    const pixelpack::test::TempDir dir {"pixelpack-texture-unwritable"};

    CHECK_FALSE(pixelpack::WriteTexture(MakeGradient(), dir.GetPath() / "missing" / "atlas.png").has_value());
}

TEST_CASE("BytesPerPixel follows the pixel format")
{
    CHECK(pixelpack::GetBytesPerPixel(pixelpack::PixelFormat::rgba8888) == 4);
    CHECK(pixelpack::GetBytesPerPixel(pixelpack::PixelFormat::rgb888) == 3);
    CHECK(pixelpack::GetBytesPerPixel(pixelpack::PixelFormat::rgba4444) == 2);
    CHECK(pixelpack::GetBytesPerPixel(pixelpack::PixelFormat::rgba5551) == 2);
    CHECK(pixelpack::GetBytesPerPixel(pixelpack::PixelFormat::rgb565) == 2);
    CHECK(pixelpack::GetBytesPerPixel(pixelpack::PixelFormat::grayAlpha) == 2);
    CHECK(pixelpack::GetBytesPerPixel(pixelpack::PixelFormat::gray) == 1);
    CHECK(pixelpack::GetBytesPerPixel(pixelpack::PixelFormat::alpha) == 1);
}
