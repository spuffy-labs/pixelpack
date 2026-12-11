#include "gui/app/folder_snapshot.hpp"
#include "core/utf8.hpp"
#include <algorithm>

namespace pixelpack::gui
{
    namespace
    {
        void AppendSpritePaths(const FileTree &tree, const std::filesystem::path &dir, std::vector<std::filesystem::path> &paths)
        {
            for (const auto &folder : tree.folders)
            {
                AppendSpritePaths(folder, dir / ConvertFromUtf8(folder.name), paths);
            }

            for (const auto &file : tree.files)
            {
                paths.push_back(dir / ConvertFromUtf8(file));
            }
        }

        [[nodiscard]] FolderView MakeFolderView(const std::filesystem::path &path, const FolderScan &scan)
        {
            FolderView view {.path = path, .error = scan.error};

            if (!scan.error.empty())
            {
                return view;
            }

            std::vector<std::string> names {};

            for (const auto &file : scan.files)
            {
                names.push_back(file.name);
            }

            std::ranges::sort(names);
            view.fileCount = names.size();
            view.tree = BuildFileTree(names);
            return view;
        }
    }

    FolderView MakeScanningView(const std::filesystem::path &path)
    {
        return {.isScanning = true, .path = path};
    }

    FolderSnapshot MakeSnapshot(const std::vector<std::filesystem::path> &folders, const std::filesystem::path &output, const std::uint64_t generation, const std::stop_token stop)
    {
        FolderSnapshot snapshot {.generation = generation, .scans = ScanFolders(folders, output, stop)};

        snapshot.fingerprint = FingerprintImages(snapshot.scans);

        for (std::size_t idx {0}; idx < folders.size(); ++idx)
        {
            snapshot.folders.push_back(MakeFolderView(folders[idx], snapshot.scans[idx]));
        }

        snapshot.spritePaths = CollectSpritePaths(snapshot.folders);
        return snapshot;
    }

    std::vector<std::filesystem::path> CollectSpritePaths(const std::vector<FolderView> &folders)
    {
        std::vector<std::filesystem::path> paths {};

        for (const auto &folder : folders)
        {
            AppendSpritePaths(folder.tree, folder.path, paths);
        }

        return paths;
    }
}
