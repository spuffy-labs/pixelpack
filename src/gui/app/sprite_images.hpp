#pragma once

#include "core/image/image.hpp"
#include "gui/app/document.hpp"
#include "gui/platform/gl_texture.hpp"
#include <imgui.h>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <stop_token>
#include <thread>
#include <vector>

namespace pixelpack::gui
{
    struct SpriteImage
    {
        int w {0};
        int h {0};
        bool isLoaded {false};
        bool isFailed {false};
        ImTextureID texture {};
    };

    class SpriteImages
    {
    public:

        SpriteImages()
            : worker {[this](const std::stop_token stop)
            {
                DecodeQueued(stop);
            }}
        {}

        ~SpriteImages();
        SpriteImages(const SpriteImages &) = delete;
        SpriteImages &operator = (const SpriteImages &) = delete;

        [[nodiscard]] SpriteImage Request(const std::filesystem::path &path);
        void Sync(const Document &doc);

    private:

        struct Entry
        {
            std::unique_ptr<GlTexture> texture {};
            SpriteImage image {};
        };

        struct Decoded
        {
            std::uint64_t generation {0};
            std::filesystem::path path {};
            std::optional<Image> image {};
        };

        [[nodiscard]] std::vector<Decoded> TakeDecoded(const std::size_t currentFilesRevision);
        void DecodeQueued(const std::stop_token stop);

        std::size_t filesRevision {0};
        std::uint64_t generation {0};
        std::map<std::filesystem::path, Entry> entries {};
        std::mutex mutex {};
        std::condition_variable_any wake {};
        std::vector<std::filesystem::path> queue {};
        std::vector<Decoded> decoded {};
        std::jthread worker {};
    };
}
