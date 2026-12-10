#pragma once

#include "gui/app/document.hpp"
#include <cstddef>
#include <filesystem>
#include <future>
#include <thread>
#include <vector>

namespace pixelpack::gui
{
    class CopyFinder
    {
    public:

        [[nodiscard]] const std::vector<std::filesystem::path> &Find(const Document &doc, const std::filesystem::path &path);

    private:

        void Start(const Document &doc, const std::filesystem::path &path);

        std::size_t revision {0};
        std::filesystem::path searched {};
        std::vector<std::filesystem::path> copies {};
        std::future<std::vector<std::filesystem::path>> pending {};
        std::jthread worker {};
    };
}
