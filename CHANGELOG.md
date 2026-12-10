# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.1.1] - 2026-12-10

### Fixed

- Crash on Windows when exporting sprites, folders or output paths with non-ASCII names, such as accented letters.

## [0.1.0] - 2026-12-10

First public release.

### Added

- Desktop app with a live atlas preview, smart folders that follow the files on disk, drag and drop, and a light and a dark theme.
- Command-line tool for build pipelines and CI, and `.pixp` project files shared by the app and the command line.
- Deterministic output: the same input gives the same bytes.
- Packing methods Basic, Grid, MaxRects and Polygon, with Fast, Good and Best effort, optional rotation, multiple atlases, and size constraints (maximum, fixed, multiple of 4, power of 2, square).
- Trimming (four modes and a polygon outline), padding, extrusion, and scaling of the whole atlas or of single sprites and folders, with six filters.
- Storing identical, flipped and rotated copies of a sprite only once.
- 9-slice sprites with an editor, tiled or stretched fills, content padding and a smaller middle in the atlas.
- Textures in PNG, JPEG, BMP and TGA, with several pixel formats and transparency handling.
- Data formats: PixelPack JSON, Phaser and Pixi JSON, Sparrow XML, Cocos2d plist, Spine and libGDX atlas, and Godot 4 resources.
- Packages for Linux (x86_64) and Windows (x86_64).
