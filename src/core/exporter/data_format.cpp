#include "core/exporter/data_format.hpp"
#include <utility>

namespace pixelpack
{
    namespace
    {
        constexpr FormatSupport kPhaserSupport {.canRotateSlices = false, .canStackFlipped = false, .canStackRotated = false, .canDrawPolygons = false, .canKeepPosition = false, .canTileSlices = false};
        constexpr FormatSupport kSparrowSupport {.canRotate = false, .canRotateSlices = false, .canSlice = false, .canStackFlipped = false, .canStackRotated = false, .canDrawPolygons = false, .canKeepPosition = false};
        constexpr FormatSupport kCocosSupport {.canRotateSlices = false, .canSlice = false, .canStackFlipped = false, .canStackRotated = false, .canDrawPolygons = false, .canKeepPosition = false};
        constexpr FormatSupport kSpineSupport {.rotationTurns = 3, .canRotateSlices = false, .canStackFlipped = false, .canStackRotated = false, .canDrawPolygons = false, .canKeepPosition = false, .canTileSlices = false};
        constexpr FormatSupport kGodotSupport {.canRotate = false, .canRotateSlices = false, .canStackFlipped = false, .canStackRotated = false, .canDrawPolygons = false, .canKeepPosition = false};
    }

    FormatSupport GetFormatSupport(const DataFormat format) noexcept
    {
        switch (format)
        {
        case DataFormat::phaser: return kPhaserSupport;
        case DataFormat::sparrow: return kSparrowSupport;
        case DataFormat::cocos: return kCocosSupport;
        case DataFormat::spine: return kSpineSupport;
        case DataFormat::godot: return kGodotSupport;
        case DataFormat::json: return {};
        }

        std::unreachable();
    }

    const char *GetDataFormatLabel(const DataFormat format) noexcept
    {
        return FindOption(kDataFormats, format).label;
    }

    std::string_view GetDataFormatName(const DataFormat format) noexcept
    {
        return FindOption(kDataFormats, format).name;
    }

    std::expected<DataFormat, std::string> ParseDataFormat(const std::string_view name)
    {
        return ParseOption(kDataFormats, name, "data format");
    }
}
