#pragma once

#include <string_view>

namespace pixelpack
{
    [[nodiscard]] std::string_view GetVersion() noexcept;
}