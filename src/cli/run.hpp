#pragma once

#include <ostream>
#include <span>
#include <string>

namespace pixelpack::cli
{
    [[nodiscard]] int Run(const std::span<const std::string> arguments, std::ostream &out, std::ostream &err);
}
