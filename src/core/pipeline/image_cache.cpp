#include "core/pipeline/image_cache.hpp"

namespace pixelpack
{
    std::expected<Image, std::string> ImageCache::Read(const ImageFile &file)
    {
        const auto found {entries.find(file.path)};

        if (found != entries.end() && found->second.size == file.size && found->second.modified == file.modified)
        {
            found->second.wasUsed = true;
            return found->second.image;
        }

        auto image {ReadImage(file.path)};

        if (image)
        {
            Store(file, *image);
        }

        return image;
    }

    void ImageCache::Prune()
    {
        for (auto item {entries.begin()}; item != entries.end();)
        {
            if (item->second.wasUsed)
            {
                item->second.wasUsed = false;
                ++item;
                continue;
            }

            usedBytes -= item->second.image.pixels.size();
            item = entries.erase(item);
        }
    }

    void ImageCache::Store(const ImageFile &file, const Image &image)
    {
        Erase(file.path);

        if (usedBytes + image.pixels.size() > budget)
        {
            return;
        }

        usedBytes += image.pixels.size();
        entries.emplace(file.path, Entry {.size = file.size, .modified = file.modified, .wasUsed = true, .image = image});
    }

    void ImageCache::Erase(const std::filesystem::path &path)
    {
        const auto found {entries.find(path)};

        if (found == entries.end())
        {
            return;
        }

        usedBytes -= found->second.image.pixels.size();
        entries.erase(found);
    }
}
