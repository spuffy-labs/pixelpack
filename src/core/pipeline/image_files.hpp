#pragma once

#include <cstdint>
#include <expected>
#include <filesystem>
#include <stop_token>
#include <string>
#include <vector>

namespace pixelpack
{
    struct ImageFile
    {
        std::uintmax_t size {0};
        std::int64_t modified {0};
        std::string name {};
        std::filesystem::path path {};
    };

    struct FolderScan
    {
        std::string error {};
        std::vector<ImageFile> files {};
    };

    [[nodiscard]] std::uint64_t FingerprintImages(const std::vector<FolderScan> &scans);
    [[nodiscard]] std::vector<FolderScan> ScanFolders(const std::vector<std::filesystem::path> &folders, const std::filesystem::path &output = {}, const std::stop_token stop = {});
    [[nodiscard]] std::expected<std::vector<ImageFile>, std::string> MergeScans(const std::vector<FolderScan> &scans);
    [[nodiscard]] std::expected<std::vector<ImageFile>, std::string> CollectImageFiles(const std::vector<std::filesystem::path> &folders, const std::filesystem::path &output);
}
