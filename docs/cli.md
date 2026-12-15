# Command line

`pixelpack` packs images from scripts and CI. Run `pixelpack pack --help` for the full list of options.

## Quick start

Pack one or more smart folders of images (searched recursively) into an atlas (`atlas.png`) and its data file (`atlas.json`):

```bash
pixelpack pack sprites -o build/atlas
pixelpack pack sprites ui/icons -o build/atlas --max-size 2048 --padding 2 --format hash
```

Sprite names in the data are the paths relative to their smart folder. Two sprites with the same name are an error.

To pack a project file saved from the app:

```bash
pixelpack pack -p hero.pixp
```

Command-line options override the values from the project file.

## Atlas size

By default the packer chooses the smallest atlas that fits, up to `--max-size` (or `--max-width` and `--max-height`) pixels. Among atlases whose area is within 1% of the smallest, it picks the squarest one, so a huge `--max-size` does not produce a very tall, narrow atlas.

| Option | Effect |
|---|---|
| `--fixed-width`, `--fixed-height` | Force an exact side (the other one is still chosen) |
| `--size-constraint` | Limit the chosen sides: `any`, `multiple-of-4` or `power-of-2` |
| `--force-square` | Make the atlas square |
| `--multipack` | Use as many atlases as needed, written as `<output>-0`, `<output>-1`, and so on |

## Layout

| Option | Effect |
|---|---|
| `--placing-method` | `basic` (rows), `grid` (equal cells, also for strips), `max-rects` (default) or `polygon` (the convex outline of each sprite is packed and exported as a mesh) |
| `--pack-mode` | Packing effort: `fast`, `good` or `best` (slower, smallest atlas) |
| `--heuristic` | MaxRects rule: `best`, `short-side-fit`, `long-side-fit`, `area-fit`, `bottom-left` or `contact-point` |
| `--rotate` | Allow 90 degree rotation (not used by `grid`) |
| `--padding` | Space between sprites |
| `--border-padding` | Space between the sprites and the edge of the atlas |
| `--extrude` | Repeat the edge pixels of every sprite outwards |
| `--scale`, `--scale-mode` | Scale all sprites by 1 to 100 percent, with `nearest`, `box`, `bilinear`, `bicubic`, `mitchell` or `lanczos` |

## Trimming

`--trim-mode` takes `none` (default), `trim`, `trim-keep-position`, `trim-flush-position` or `polygon`.

`--trim-margin` (default 1, can be 0) is the number of transparent pixels kept around the visible part, and `--transparency-threshold` (1 to 255) is the alpha below which a pixel counts as transparent.

## Duplicates

`--stack-identical`, `--stack-flipped` and `--stack-rotated` store sprites that are copies of another sprite only once: identical copies, copies flipped horizontally or vertically, and copies rotated by 90, 180 or 270 degrees. Enabling both flipped and rotated also finds flipped and rotated copies. Pixels that are fully transparent are considered equal whatever their color.

## Texture

The texture is a PNG by default.

| Option | Effect |
|---|---|
| `--texture-format` | `png`, `jpeg`, `bmp` or `tga` |
| `--compression` | PNG compression level (0-9) or JPEG quality (1-100) |
| `--pixel-format` | `rgba8888`, `rgba4444`, `rgba5551`, `rgb888`, `rgb565`, `gray-alpha`, `gray` or `alpha`. JPEG cannot store alpha, BMP cannot store gray with alpha |
| `--transparency` | `keep` (default), `clear` (black), `bleed` (the color of the edges is spread into transparent pixels) or `premultiply` |

## Data file

`--data-format` selects the data file the game reads:

| Value | File | For |
|---|---|---|
| `json` (default) | `<output>.json` | PixelPack JSON, with every feature |
| `phaser` | `<output>.json` | Plain TexturePacker JSON for Phaser, Pixi and other loaders |
| `sparrow` | `<output>.xml` | Starling, OpenFL, HaxeFlixel and Phaser |
| `cocos2d` | `<output>.plist` | Cocos2d-x |
| `spine` | `<output>.atlas` | Spine runtimes and libGDX |
| `godot` | `<output>/` | A Godot 4 resource per sprite |

`--format` chooses the JSON layout, `array` or `hash`. See [Data formats](data-formats.md) for what each file contains.

## Per-sprite scale

Single sprites, or every sprite in a folder, can be made smaller with `--sprite-scale PATH=FACTOR` (0.01 to 1, repeat the option for more paths):

```bash
pixelpack pack sprites -o build/atlas --sprite-scale sprites/boss.png=0.1 --sprite-scale sprites/ui=0.5
```

The rule closest to a sprite wins, so a sprite keeps its own scale inside a scaled folder. The factor multiplies `--scale`.

## Disabled sprites

A sprite you are not sure about can be left out of the atlas without deleting the file: `--disable PATH` disables one sprite, or every sprite in a folder (repeat the option for more paths).

```bash
pixelpack pack sprites -o build/atlas --disable sprites/boss.png --disable sprites/wip
```

`--disabled-mode` chooses what happens to them:

- `placeholder` (default): the atlas gets a 3×3 magenta block and every disabled sprite keeps its frame, with its own name and size, pointing at the magenta pixel in the middle. A game that still draws the sprite shows a magenta box instead of failing to find it. The block is packed only when at least one sprite is disabled.
- `remove`: disabled sprites are left out of the atlas and of the data file.

## 9-slice

UI sprites that the game draws at many sizes (buttons, panels, frames) can get a 9-slice with `--nine-slice PATH=LEFT,TOP,RIGHT,BOTTOM`:

```bash
pixelpack pack sprites -o build/atlas --nine-slice sprites/ui/button.png=6,6,6,4
```

The borders are in image pixels and are scaled with the sprite; the closest rule wins, as for `--sprite-scale`. A sliced sprite is never trimmed. The fill modes, the content padding and the size of the middle in the atlas are set in the project file or in the app.

## Project files

A project file (`.pixp`, written in TOML) stores all the settings. Relative paths are resolved next to the project file, and when `output` is missing the atlas is written next to the project file, named after it:

```toml
smart-folders = ["sprites", "ui/icons"]
output = "atlas"
max-size = 2048
padding = 2
format = "hash"
data-format = "json"
```

The keys have the same names as the command-line options, without the leading dashes: `max-size`, `max-width`, `max-height`, `fixed-width`, `fixed-height`, `size-constraint`, `force-square`, `texture-format`, `pixel-format`, `compression`, `transparency`, `scale`, `scale-mode`, `placing-method`, `pack-mode`, `heuristic`, `multipack`, `rotate`, `stack-identical`, `stack-flipped`, `stack-rotated`, `trim-mode`, `trim-margin`, `transparency-threshold`, `disabled-mode`, `extrude`, `border-padding` and `padding`.

The scale of single sprites and folders is a table of paths, relative to the project file:

```toml
[sprite-scales]
"sprites/boss.png" = 0.1
"sprites/ui" = 0.5
```

The 9-slices are tables of the same kind. `borders` and `padding` are left, top, right and bottom in image pixels. `fill-x` and `fill-y` are `"stretch"`, `"tile"` (the middle repeats and the last copy is cut) or `"tile-fit"` (the middle repeats a whole number of times, slightly stretched). `middle` is the width and height, in image pixels, that a stretched middle keeps in the atlas: the game stretches the middle anyway, so a gradient survives with far fewer pixels, and a plain middle needs only 1 (0 keeps that side whole; tiled middles are always stored whole). `false` turns off a 9-slice inherited from a folder:

```toml
[sprite-slices."sprites/ui"]
borders = [8, 8, 8, 8]

[sprite-slices."sprites/ui/button.png"]
borders = [6, 6, 6, 4]
padding = [8, 4, 8, 4]
fill-x = "stretch"
fill-y = "stretch"
middle = [13, 1]

[sprite-slices]
"sprites/ui/logo.png" = false
```

Disabled sprites are a table of the same kind. `false` enables again a sprite inside a disabled folder:

```toml
[disabled-sprites]
"sprites/wip" = true
"sprites/wip/hero.png" = false
"sprites/boss.png" = true
```
