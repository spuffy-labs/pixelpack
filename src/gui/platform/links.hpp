#pragma once

namespace pixelpack::gui
{
    enum class Link
    {
        repository,
        releases,
        support
    };

    [[nodiscard]] bool OpenLink(const Link link);
    [[nodiscard]] const char *GetLinkUrl(const Link link) noexcept;
}
