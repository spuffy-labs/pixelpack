#include "core/image/image.hpp"
#include "core/utf8.hpp"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#include <stb/stb_image.h>
#include <fstream>
#include <memory>
#include <vector>

namespace pixelpack
{
    std::expected<Image, std::string> DecodeImage(const std::span<const std::uint8_t> bytes)
    {
        auto w {0};
        auto h {0};
        auto sourceChannels {0};
        auto *const decoded {stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &w, &h, &sourceChannels, kChannelCount)};

        if (!decoded)
        {
            return std::unexpected(std::string(stbi_failure_reason()));
        }

        const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> owner(decoded, &stbi_image_free);
        const auto bytesCount {ComputePixelOffset(w, 0, h)};
        return Image {.w = w, .h = h, .pixels = std::vector<std::uint8_t>(decoded, decoded + bytesCount)};
    }

    std::expected<Image, std::string> ReadImage(const std::filesystem::path &path)
    {
        std::ifstream file(path, std::ios::binary | std::ios::ate);

        if (!file)
        {
            return std::unexpected("cannot open " + ConvertToUtf8(path));
        }

        const std::streamsize size {file.tellg()};

        if (size < 0)
        {
            return std::unexpected("cannot read " + ConvertToUtf8(path));
        }

        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));

        file.seekg(0);
        file.read(reinterpret_cast<char *>(bytes.data()), size);

        if (file.gcount() != size)
        {
            return std::unexpected("cannot read " + ConvertToUtf8(path));
        }

        const auto AddPath = [&path](const std::string &error) { return ConvertToUtf8(path) + ": " + error; };
        return DecodeImage(bytes).transform_error(AddPath);
    }
}
