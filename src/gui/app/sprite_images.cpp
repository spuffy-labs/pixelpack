#include "gui/app/sprite_images.hpp"
#include <iterator>
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        constexpr std::size_t kUploadsPerFrame {8};
    }

    SpriteImages::~SpriteImages()
    {
        worker.request_stop();
        wake.notify_all();
    }

    SpriteImage SpriteImages::Request(const std::filesystem::path &path)
    {
        if (const auto found {entries.find(path)}; found != entries.end())
        {
            return found->second.image;
        }

        entries.emplace(path, Entry {.texture = std::make_unique<GlTexture>()});

        {
            const std::scoped_lock lock {mutex};
            queue.push_back(path);
        }

        wake.notify_one();
        return SpriteImage {};
    }

    void SpriteImages::Sync(const Document &doc)
    {
        for (const auto &item : TakeDecoded(doc.GetFilesRevision()))
        {
            const auto found {entries.find(item.path)};

            if (item.generation != generation || found == entries.end())
            {
                continue;
            }

            auto &entry {found->second};

            if (item.image && entry.texture->Upload(*item.image))
            {
                entry.image = SpriteImage {.w = item.image->w, .h = item.image->h, .isLoaded = true, .texture = static_cast<ImTextureID>(entry.texture->GetId())};
            }
            else
            {
                entry.image.isFailed = true;
            }
        }
    }

    std::vector<SpriteImages::Decoded> SpriteImages::TakeDecoded(const std::size_t currentFilesRevision)
    {
        const std::scoped_lock lock {mutex};

        if (filesRevision != currentFilesRevision)
        {
            filesRevision = currentFilesRevision;
            entries.clear();
            queue.clear();
            decoded.clear();
            ++generation;
            return {};
        }

        const auto count {static_cast<std::ptrdiff_t>(std::min(decoded.size(), kUploadsPerFrame))};
        std::vector<Decoded> ready {};

        std::ranges::move(decoded.begin(), decoded.begin() + count, std::back_inserter(ready));
        decoded.erase(decoded.begin(), decoded.begin() + count);
        return ready;
    }

    void SpriteImages::DecodeQueued(const std::stop_token stop)
    {
        const auto HasQueued = [this]
        {
            return !queue.empty();
        };

        while (!stop.stop_requested())
        {
            std::filesystem::path path {};
            std::uint64_t current {0};

            {
                std::unique_lock lock {mutex};

                if (!wake.wait(lock, stop, HasQueued))
                {
                    return;
                }

                path = std::move(queue.back());
                queue.pop_back();
                current = generation;
            }

            auto image {ReadImage(path)};
            const std::scoped_lock lock {mutex};
            decoded.push_back(Decoded {.generation = current, .path = std::move(path), .image = image ? std::optional {std::move(*image)} : std::nullopt});
        }
    }
}
