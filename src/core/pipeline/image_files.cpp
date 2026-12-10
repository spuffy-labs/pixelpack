#include "core/pipeline/image_files.hpp"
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

        [[nodiscard]] std::expected<std::vector<ImageFile>, std::string> CollectFolder(const std::filesystem::path &dir, const std::filesystem::path &output)
        {
            std::error_code error {};
            std::vector<ImageFile> files {};
            std::filesystem::recursive_directory_iterator iterator {dir, error};
            const std::filesystem::recursive_directory_iterator end {};

            for (; !error && iterator != end; iterator.increment(error))
            {
                std::error_code ignored {};
                const auto &path {iterator->path()};

                if (iterator->is_regular_file(ignored) && IsImageFile(path) && !IsOutputImage(path, output))
                {
                    files.push_back({.name = ConvertToGenericUtf8(std::filesystem::relative(path, dir)), .path = path});
                }
            }

            if (error)
            {
                return std::unexpected(std::format("cannot read {}: {}", ConvertToUtf8(dir), error.message()));
            }

            return files;
        }
    }

    std::uint64_t FingerprintImages(const std::vector<std::filesystem::path> &folders, const std::filesystem::path &output)
    {
        std::uint64_t hash {0};

        const auto Mix = [&hash](const std::uint64_t value)
        {
            hash = (hash ^ value) * kFnvPrime;
        };

        for (const auto &folder : folders)
        {
            const auto files {CollectFolder(folder, output)};

            if (!files)
            {
                Mix(kUnreadableFolderMark);
                continue;
            }

            for (const auto &file : *files)
            {
                std::error_code ignored {};

                for (const auto character : file.name)
                {
                    Mix(static_cast<unsigned char>(character));
                }

                Mix(std::filesystem::file_size(file.path, ignored));
                Mix(static_cast<std::uint64_t>(std::filesystem::last_write_time(file.path, ignored).time_since_epoch().count()));
            }
        }

        return hash;
    }

    std::expected<std::vector<ImageFile>, std::string> CollectImageFiles(const std::vector<std::filesystem::path> &folders, const std::filesystem::path &output)
    {
        std::vector<ImageFile> files {};

        for (const auto &folder : folders)
        {
            const auto folderFiles {CollectFolder(folder, output)};

            if (!folderFiles)
            {
                return std::unexpected(folderFiles.error());
            }

            files.insert(files.end(), folderFiles->begin(), folderFiles->end());
        }

        std::ranges::sort(files, {}, &ImageFile::name);

        const auto duplicate {std::ranges::adjacent_find(files, {}, &ImageFile::name)};

        if (duplicate != files.end())
        {
            return std::unexpected(std::format("two sprites are named {}: {} and {}", duplicate->name, ConvertToUtf8(duplicate->path), ConvertToUtf8(std::next(duplicate)->path)));
        }

        return files;
    }

    std::expected<std::vector<std::string>, std::string> ListImageNames(const std::filesystem::path &folder, const std::filesystem::path &output)
    {
        const auto files {CollectFolder(folder, output)};

        if (!files)
        {
            return std::unexpected(files.error());
        }

        std::vector<std::string> names {};

        for (const auto &file : *files)
        {
            names.push_back(file.name);
        }

        std::ranges::sort(names);
        return names;
    }
}
