#include "gui/platform/links.hpp"
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#else
#include <cstdlib>
#include <format>
#endif
#include <utility>

namespace pixelpack::gui
{
    bool OpenLink(const Link link)
    {
#ifdef _WIN32
        constexpr INT_PTR kMaxErrorCode {32};
        return reinterpret_cast<INT_PTR>(ShellExecuteA(nullptr, "open", GetLinkUrl(link), nullptr, nullptr, SW_SHOWNORMAL)) > kMaxErrorCode;
#else
        const auto command {std::format("command -v xdg-open >/dev/null && (xdg-open '{}' >/dev/null 2>&1 &)", GetLinkUrl(link))};
        return std::system(command.c_str()) == 0;
#endif
    }

    const char *GetLinkUrl(const Link link) noexcept
    {
        switch (link)
        {
        case Link::repository: return "https://github.com/spuffy-labs/pixelpack";
        case Link::releases: return "https://github.com/spuffy-labs/pixelpack/releases/latest";
        case Link::support: return "https://buymeacoffee.com/spuffy";
        }

        std::unreachable();
    }
}
