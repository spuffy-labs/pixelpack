#pragma once

#include <expected>
#include <string>

namespace pixelpack::gui
{
    [[nodiscard]] std::expected<std::string, std::string> FetchLatestRelease();
}
