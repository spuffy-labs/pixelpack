#pragma once

#include <span>
#include <string>
#include <vector>

namespace pixelpack
{
    struct FileTree
    {
        std::string name {};
        std::vector<FileTree> folders {};
        std::vector<std::string> files {};
    };

    [[nodiscard]] FileTree BuildFileTree(const std::span<const std::string> names);
}
