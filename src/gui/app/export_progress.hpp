#pragma once

#include <cstddef>
#include <string>

namespace pixelpack::gui
{
    struct ExportProgress
    {
        std::size_t done {0};
        std::size_t total {0};
        bool isActive {false};
        std::string step {};
    };
}
