#pragma once

#include "core/image/image.hpp"
#include "core/pipeline/image_files.hpp"
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <string>
#include <unordered_map>

namespace pixelpack
{
    inline constexpr std::size_t kImageCacheBudget {256U * 1024U * 1024U};

    class ImageCache
    {
    public:

        explicit ImageCache(const std::size_t budget)
            : budget {budget}
        {}

        [[nodiscard]] std::expected<Image, std::string> Read(const ImageFile &file);
        void Prune();

    private:

        struct Entry
        {
            std::uintmax_t size {0};
            std::int64_t modified {0};
            bool wasUsed {false};
            Image image {};
        };

        void Store(const ImageFile &file, const Image &image);
        void Erase(const std::filesystem::path &path);

        std::size_t budget {0};
        std::size_t usedBytes {0};
        std::unordered_map<std::filesystem::path, Entry> entries {};
    };
}
