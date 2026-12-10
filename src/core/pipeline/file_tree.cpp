#include "core/pipeline/file_tree.hpp"
#include <string_view>

namespace pixelpack
{
    namespace
    {
        [[nodiscard]] FileTree &FindOrAddFolder(FileTree &parent, const std::string_view name)
        {
            for (auto &folder : parent.folders)
            {
                if (folder.name == name)
                {
                    return folder;
                }
            }

            return parent.folders.emplace_back(FileTree {.name = std::string {name}});
        }
    }

    FileTree BuildFileTree(const std::span<const std::string> names)
    {
        FileTree root {};

        for (const auto &name : names)
        {
            auto *folder {&root};
            std::string_view rest {name};

            for (auto separator {rest.find('/')}; separator != std::string_view::npos; separator = rest.find('/'))
            {
                folder = &FindOrAddFolder(*folder, rest.substr(0, separator));
                rest.remove_prefix(separator + 1);
            }

            folder->files.emplace_back(rest);
        }

        return root;
    }
}
