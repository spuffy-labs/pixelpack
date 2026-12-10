#pragma once

#include "core/image/image.hpp"

namespace pixelpack::gui
{
    enum class Wrap
    {
        clamp,
        mirroredRepeat
    };

    class GlTexture
    {
    public:

        GlTexture() = default;
        ~GlTexture();
        GlTexture(const GlTexture &) = delete;
        GlTexture &operator = (const GlTexture &) = delete;

        [[nodiscard]] unsigned int GetId() const noexcept;
        [[nodiscard]] bool Upload(const Image &image, const Wrap wrap = Wrap::clamp);

    private:

        unsigned int id {0};
    };

    [[nodiscard]] bool LoadOpenGl();
}
