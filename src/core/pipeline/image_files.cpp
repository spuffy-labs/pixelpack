#include "core/pipeline/image_files.hpp"
#include "core/packing/packer.hpp"
#include "core/texture/texture.hpp"
#include "core/utf8.hpp"
#include <cctype>
#include <iterator>
#include <system_error>

namespace pixelpack
{
    namespace
    {
        constexpr std::array kImageExtensions {".png", ".jpg", ".jpeg", ".bmp", ".tga"};
        constexpr std::uint64_t kFnvPrime {1099511628211};
        constexpr std::uint64_t kUnreadableFolderMark {1};

        [[nodiscard]] bool IsSheetSuffix(const std::string_view suffix)
        {
            const auto IsDigit = [](const unsigned char character)
            {
                return std::isdigit(character) != 0;
            };

            const auto isNumbered {suffix.size() > 1 && suffix.front() == '-' && std::ranges::all_of(suffix.substr(1), IsDigit)};
            return suffix.empty() || isNumbered;
        }

        [[nodiscard]] std::string GetLowerExtension(const std::filesystem::path &path)
        {
            const auto ToLower = [](const unsigned char character)
            {
                return static_cast<char>(std::tolower(character));
            };

            auto extension {ConvertToUtf8(path.extension())};
            std::ranges::transform(extension, extension.begin(), ToLower);
            return extension;
        }

        [[nodiscard]] bool IsImageFile(const std::filesystem::path &path)
        {
            return std::ranges::contains(kImageExtensions, std::string_view {GetLowerExtension(path)});
        }

        [[nodiscard]] bool HasTextureExtension(const std::filesystem::path &path)
        {
            const auto extension {GetLowerExtension(path)};
            const auto IsTextureExtension = [&extension](const auto &option)
            {
                return GetExtension(option.value) == extension;
            };

            return std::ranges::any_of(kTextureFormats, IsTextureExtension);
        }

        [[nodiscard]] bool IsOutputImage(const std::filesystem::path &path, const std::filesystem::path &output)
        {
            if (output.empty())
            {
                return false;
            }

            const auto name {ConvertToUtf8(path.stem())};
            const auto base {ConvertToUtf8(output.filename())};

            if (!name.starts_with(base) || !HasTextureExtension(path) || !IsSheetSuffix(std::string_view {name}.substr(base.size())))
            {
                return false;
            }

            std::error_code ignored {};
            const auto dir {output.parent_path().empty() ? std::filesystem::path {"."} : output.parent_path()};
            return std::filesystem::equivalent(path.parent_path(), dir, ignored);
        }

        [[nodiscard]] ImageFile MakeImageFile(const std::filesystem::directory_entry &entry, const std::filesystem::path &dir)
        {
            std::error_code ignored {};
            const auto &path {entry.path()};

            return {.size = entry.file_size(ignored), .modified = entry.last_write_time(ignored).time_since_epoch().count(), .name = ConvertToGenericUtf8(path.lexically_relative(dir)), .path = path};
        }

        [[nodiscard]] FolderScan ScanFolder(const std::filesystem::path &dir, const std::filesystem::path &output, const std::stop_token stop)
        {
            std::error_code error {};
            FolderScan scan {};
            std::filesystem::recursive_directory_iterator iterator {dir, error};
            const std::filesystem::recursive_directory_iterator end {};

            for (; !error && iterator != end; iterator.increment(error))
            {
                if (stop.stop_requested())
                {
                    return {.error = std::string {kCancelled}};
                }

                std::error_code ignored {};
                const auto &entry {*iterator};

                if (entry.is_regular_file(ignored) && IsImageFile(entry.path()) && !IsOutputImage(entry.path(), output))
                {
                    scan.files.push_back(MakeImageFile(entry, dir));
                }
            }

            if (error)
            {
                return {.error = std::format("cannot read {}: {}", ConvertToUtf8(dir), error.message())};
            }

            return scan;
        }
    }

    std::uint64_t FingerprintImages(const std::vector<FolderScan> &scans)
    {
        std::uint64_t hash {0};

        const auto Mix = [&hash](const std::uint64_t value)
        {
            hash = (hash ^ value) * kFnvPrime;
        };

        for (const auto &scan : scans)
        {
            if (!scan.error.empty())
            {
                Mix(kUnreadableFolderMark);
                continue;
            }

            for (const auto &file : scan.files)
            {
                for (const auto character : file.name)
                {
                    Mix(static_cast<unsigned char>(character));
                }

                Mix(file.size);
                Mix(static_cast<std::uint64_t>(file.modified));
            }
        }

        return hash;
    }

    std::vector<FolderScan> ScanFolders(const std::vector<std::filesystem::path> &folders, const std::filesystem::path &output, const std::stop_token stop)
    {
        std::vector<FolderScan> scans {};

        for (const auto &folder : folders)
        {
            scans.push_back(ScanFolder(folder, output, stop));
        }

        return scans;
    }

    std::expected<std::vector<ImageFile>, std::string> MergeScans(const std::vector<FolderScan> &scans)
    {
        std::vector<ImageFile> files {};

        for (const auto &scan : scans)
        {
            if (!scan.error.empty())
            {
                return std::unexpected(scan.error);
            }

            files.insert(files.end(), scan.files.begin(), scan.files.end());
        }

        std::ranges::sort(files, {}, &ImageFile::name);

        const auto duplicate {std::ranges::adjacent_find(files, {}, &ImageFile::name)};

        if (duplicate != files.end())
        {
            return std::unexpected(std::format("two sprites are named {}: {} and {}", duplicate->name, ConvertToUtf8(duplicate->path), ConvertToUtf8(std::next(duplicate)->path)));
        }

        return files;
    }

    std::expected<std::vector<ImageFile>, std::string> CollectImageFiles(const std::vector<std::filesystem::path> &folders, const std::filesystem::path &output)
    {
        return MergeScans(ScanFolders(folders, output));
    }
}
