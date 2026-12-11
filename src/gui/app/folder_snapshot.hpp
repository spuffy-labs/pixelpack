#pragma once

#include "core/pipeline/file_tree.hpp"
#include "core/pipeline/image_files.hpp"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <stop_token>
#include <string>
#include <vector>

namespace pixelpack::gui
{
    struct FolderView
    {
        std::size_t fileCount {0};
        bool isScanning {false};
        std::filesystem::path path {};
        std::string error {};
        FileTree tree {};
    };

    struct FolderSnapshot
    {
        std::uint64_t generation {0};
        std::uint64_t fingerprint {0};
        std::vector<FolderScan> scans {};
        std::vector<FolderView> folders {};
        std::vector<std::filesystem::path> spritePaths {};
    };

    [[nodiscard]] FolderView MakeScanningView(const std::filesystem::path &path);
    [[nodiscard]] FolderSnapshot MakeSnapshot(const std::vector<std::filesystem::path> &folders, const std::filesystem::path &output, const std::uint64_t generation, const std::stop_token stop);
    [[nodiscard]] std::vector<std::filesystem::path> CollectSpritePaths(const std::vector<FolderView> &folders);
}
