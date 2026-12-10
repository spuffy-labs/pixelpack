#pragma once

#include "core/option.hpp"
#include <array>
#include <expected>
#include <string>
#include <string_view>

namespace pixelpack
{
    enum class DataFormat
    {
        json,
        phaser,
        sparrow,
        cocos,
        spine,
        godot
    };

    inline constexpr std::array kDataFormats
    {
        Option<DataFormat> {DataFormat::json, "json", "JSON (PixelPack)", "TexturePacker-style JSON that describes every PixelPack feature: stacks, 9-slices and meshes, for your own loader"},
        Option<DataFormat> {DataFormat::phaser, "phaser", "JSON (Phaser / Pixi)", "Plain TexturePacker JSON that Phaser, Pixi and most loaders read as it is, with Phaser 9-slice borders"},
        Option<DataFormat> {DataFormat::sparrow, "sparrow", "Sparrow / Starling XML", "A TextureAtlas XML file read by Starling, OpenFL, HaxeFlixel and Phaser"},
        Option<DataFormat> {DataFormat::cocos, "cocos2d", "Cocos2d plist", "A property list (format 3) read by the Cocos2d-x SpriteFrameCache"},
        Option<DataFormat> {DataFormat::spine, "spine", "Spine / libGDX", "A .atlas text file read by the Spine runtimes and libGDX, with 9-slice splits for scene2d"},
        Option<DataFormat> {DataFormat::godot, "godot", "Godot 4", "One .tres resource per sprite: an AtlasTexture, or a StyleBoxTexture for 9-slices"}
    };

    struct FormatSupport
    {
        int rotationTurns {1};
        bool canRotate {true};
        bool canRotateSlices {true};
        bool canSlice {true};
        bool canStackFlipped {true};
        bool canStackRotated {true};
        bool canDrawPolygons {true};
        bool canKeepPosition {true};
        bool canTileSlices {true};
    };

    [[nodiscard]] FormatSupport GetFormatSupport(const DataFormat format) noexcept;
    [[nodiscard]] const char *GetDataFormatLabel(const DataFormat format) noexcept;
    [[nodiscard]] std::string_view GetDataFormatName(const DataFormat format) noexcept;
    [[nodiscard]] std::expected<DataFormat, std::string> ParseDataFormat(const std::string_view name);
}
