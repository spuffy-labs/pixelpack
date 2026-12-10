#include "gui/panels/copy_finder.hpp"
#include <chrono>
#include <fstream>
#include <iterator>
#include <stop_token>
#include <utility>

namespace pixelpack::gui
{
    namespace
    {
        [[nodiscard]] std::vector<char> ReadBytes(const std::filesystem::path &path)
        {
            std::ifstream file(path, std::ios::binary);
            return std::vector<char>(std::istreambuf_iterator<char>(file), {});
        }

        [[nodiscard]] std::vector<std::filesystem::path> FindIdentical(const std::stop_token stop, const std::filesystem::path &path, const std::vector<std::filesystem::path> &candidates)
        {
            std::error_code error {};
            const auto size {std::filesystem::file_size(path, error)};

            if (error)
            {
                return {};
            }

            const auto bytes {ReadBytes(path)};
            std::vector<std::filesystem::path> found {};

            for (const auto &other : candidates)
            {
                if (stop.stop_requested())
                {
                    return {};
                }

                const auto otherSize {std::filesystem::file_size(other, error)};

                if (other != path && !error && otherSize == size && ReadBytes(other) == bytes)
                {
                    found.push_back(other);
                }
            }

            return found;
        }
    }

    const std::vector<std::filesystem::path> &CopyFinder::Find(const Document &doc, const std::filesystem::path &path)
    {
        if (path != searched || doc.GetFilesRevision() != revision)
        {
            Start(doc, path);
        }

        if (pending.valid() && pending.wait_for(std::chrono::seconds {0}) == std::future_status::ready)
        {
            copies = pending.get();
        }

        return copies;
    }

    void CopyFinder::Start(const Document &doc, const std::filesystem::path &path)
    {
        std::promise<std::vector<std::filesystem::path>> promise {};

        searched = path;
        revision = doc.GetFilesRevision();
        copies.clear();
        pending = promise.get_future();
        worker = std::jthread {[promise = std::move(promise), path, candidates = doc.GetSpritePaths()](const std::stop_token stop) mutable
        {
            promise.set_value(FindIdentical(stop, path, candidates));
        }};
    }
}
