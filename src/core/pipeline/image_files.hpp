#pragma once

#include <cstdint>
#include <expected>
#include <filesystem>
#include <string>
#include <vector>

namespace pixelpack
{
    struct ImageFile
    {
        std::string name {};
        std::filesystem::path path {};
    };

    [[nodiscard]] std::uint64_t FingerprintImages(const std::vector<std::filesystem::path> &folders, const std::filesystem::path &output = {});
    [[nodiscard]] std::expected<std::vector<ImageFile>, std::string> CollectImageFiles(const std::vector<std::filesystem::path> &folders, const std::filesystem::path &output);
    [[nodiscard]] std::expected<std::vector<std::string>, std::string> ListImageNames(const std::filesystem::path &folder, const std::filesystem::path &output = {});
}
