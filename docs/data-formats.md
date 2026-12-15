# Data formats

PixelPack writes the texture and a data file that tells your game where every sprite is. Choose the format with `--data-format` on the command line, or **Data format** in the app.

## PixelPack JSON

The `json` format follows the TexturePacker layout and adds the PixelPack features. A frame has `frame` (the rectangle in the atlas), `rotated`, `trimmed`, `spriteSourceSize` and `sourceSize`. When `rotated` is true, the sprite is stored turned 90 degrees clockwise and `frame` has the width and height of the stored image. `meta` has the `image` file, the pixel `format`, the `size` of the atlas and the `scale`.

### Trimming

The trim mode changes what `spriteSourceSize`, `sourceSize` and `trimmed` mean:

| Trim mode | Stored image | `sourceSize` | `spriteSourceSize` x, y |
|---|---|---|---|
| None | the whole sprite | sprite size | 0, 0 |
| Trim | without the transparent border | original size | offset of the trimmed area |
| Trim (keep position) | without the transparent border | trimmed size | offset of the trimmed area |
| Trim (flush position) | without the transparent border | trimmed size | 0, 0 |
| Polygon outline | without the transparent border | original size | offset of the trimmed area |

`spriteSourceSize` width and height are always the size of the stored image. `frame` never includes the extruded pixels.

### Scaled sprites

A sprite with its own scale also has a `scale` number in its frame, for example `"scale": 0.1`. `frame`, `spriteSourceSize` and `sourceSize` are in atlas pixels, so a 100×100 image with a scale of 0.1 has a 10×10 `sourceSize`: divide the sizes by `scale` to draw it at its original size. Sprites that are not scaled have no `scale` field. The global scale stays in `meta.scale`.

### Stacked sprites

A sprite that is stacked on another one has the same `frame` and `rotated` as the other sprite and a `stack` object:

```json
"stack": {"of": "hero.png", "flipX": true, "flipY": false, "rotation": 90}
```

To draw the sprite, take the image of `of`, mirror it horizontally if `flipX`, mirror it vertically if `flipY`, then rotate it clockwise by `rotation` degrees (0, 90, 180 or 270). `sourceSize` is the size of the final sprite. Identical sprites have no flip and a rotation of 0.

### 9-slice

A sprite with a 9-slice has a `nineSlice` object, in atlas pixels (scaled with the sprite):

```json
"nineSlice": {"borders": {"left": 6, "top": 6, "right": 6, "bottom": 4}, "size": {"w": 48, "h": 24}, "fill": {"x": "stretch", "y": "stretch"}, "padding": {"left": 8, "top": 4, "right": 8, "bottom": 4}}
```

The borders never stretch; the middle fills the rest as `fill` says. `size` is the size the sprite was drawn at, to draw it at its natural size. `padding` (only when set) is where the content, such as a label, goes. With a smaller `middle`, `frame` and `sourceSize` are smaller than `size` while the borders stay the same. Sliced sprites have no polygon mesh.

### Disabled sprites

With the `placeholder` disabled mode, a disabled sprite keeps its frame and has `"placeholder": true`. Its `frame` is the single magenta pixel in the middle of a 3×3 magenta block, `trimmed` is true, `spriteSourceSize` is 0, 0 and the size of the sprite, and `sourceSize` is the size of the sprite. A loader that draws the `frame` rectangle into the `spriteSourceSize` rectangle stretches the pixel into a magenta box of the sprite size; your own loader can also check `placeholder` and stretch it. The other formats describe the same pixel as a sprite trimmed to 1×1 inside its original size, so the game finds the frame and its size, and draws a single magenta pixel unless it stretches the region itself.

### Polygon meshes

With the Polygon outline trim mode, or the `polygon` placing method (which always uses it), every frame also has `vertices` (the outline, in the coordinates of `sourceSize`), `verticesUV` (the same points in atlas pixels) and `triangles` (indices of the vertices). For a stacked sprite the `vertices` are already flipped and rotated.

## Other formats

| Format | File | Notes |
|---|---|---|
| `phaser` | `<output>.json` | The JSON that Phaser, Pixi and most TexturePacker loaders read as it is: `frame`, `rotated`, `trimmed`, `spriteSourceSize` and `sourceSize` only. A 9-slice becomes `scale9Borders` (the middle rectangle, in the stored image), which Phaser 3.70 and later use for NineSlice objects. Identical copies get their own frame on the same rectangle |
| `sparrow` | `<output>.xml` | One `TextureAtlas` XML per atlas page, with a `SubTexture` per sprite. Trimmed sprites have `frameX`, `frameY` (negative), `frameWidth` and `frameHeight` |
| `cocos2d` | `<output>.plist` | One property list (format 3) per page, read by the Cocos2d-x `SpriteFrameCache`: `textureRect`, `textureRotated` (stored turned 90 degrees clockwise), `spriteOffset` (from the center, y up), `spriteSize` and `spriteSourceSize` |
| `spine` | `<output>.atlas` | The text format of the Spine runtimes and libGDX, with every atlas page in one file. A region is named after the sprite path without the extension (`ui/button`). Trimmed sprites have `offsets`, rotated sprites have `rotate: 90` (stored turned 90 degrees counter-clockwise, as libGDX expects), and 9-slices have `split` and `pad` for the libGDX `NinePatch` (Spine itself does not use them) |
| `godot` | `<output>/` | A folder named like the atlas with one Godot 4 resource per sprite, in the subfolders of the sprite: an `AtlasTexture` (`region`, plus `margin` for trimmed sprites), or a `StyleBoxTexture` for a 9-slice (`texture_margin_*`, `axis_stretch_*` for the tile fills and `content_margin_*` for the padding). The resources find the atlas with a relative path, so keep the folder next to the image inside the Godot project. The resources of sprites that are no longer packed are not deleted |

## What each format can express

Some settings describe things a format cannot express. They stay in the project, and the app dims them with a note; PixelPack packs without them for that format only.

| Setting | JSON (PixelPack) | JSON (Phaser / Pixi) | Sparrow XML | Cocos2d plist | Spine / libGDX | Godot 4 |
|---|---|---|---|---|---|---|
| Rotate sprites | yes | yes, but 9-slices stay upright | packed upright | yes | yes, but 9-slices stay upright | packed upright |
| Stack flipped sprites, stack rotated sprites | yes | copies packed on their own | copies packed on their own | copies packed on their own | copies packed on their own | copies packed on their own |
| Polygon placing method and Polygon outline | yes | MaxRects and Trim | MaxRects and Trim | MaxRects and Trim | MaxRects and Trim | MaxRects and Trim |
| Trim (keep position) | yes | exported as Trim | exported as Trim | exported as Trim | exported as Trim | exported as Trim |
| 9-slices | yes | yes | packed like any sprite | packed like any sprite | yes | yes |
| 9-slice tile fills | yes | the middle is stretched | | | the middle is stretched | yes |

Stack identical sprites works with every format.
