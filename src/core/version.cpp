#include "core/version.hpp"

namespace pixelpack
{
    std::string_view GetVersion() noexcept
    {
        return PIXELPACK_VERSION;
    }
}
