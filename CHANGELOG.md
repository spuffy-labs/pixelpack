# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- A thin bar at the bottom of the app shows the version, checks whether a newer one is available, lists the credits and links to the page to support the project. The app asks GitHub for the latest release only when you click **Check for updates**, and it never downloads or installs anything.

## [0.2.0] - 2026-12-15

### Added

- The menu next to **Find sprites by name** shows only the disabled, scaled or 9-slice sprites, so they are easy to find in nested folders and select together.
- Rows in the tree show `9-slice` and `off` next to the scale, and closed folders count the sprites inside that are disabled, scaled or have a 9-slice.
- A chain button between Max width and Max height links the two values: while it is on, choosing one also sets the other to the same size. The app remembers whether it is on.
- Sprites and folders can be disabled without deleting the files: with **Disabled** or Ctrl+D in the app (in the Atlas view, Ctrl+D disables the sprite under the mouse), with `--disable PATH` on the command line, or in the `[disabled-sprites]` table of the project. The new **Disabled sprites** setting (`disabled-mode`) chooses between a magenta placeholder, where each disabled sprite keeps its frame and size and is drawn from a magenta pixel so the game still finds it, and removing them from the atlas and the data file. Disabled sprites are dimmed in the tree and the grid, the status bar and the command line count them, and the status bar names what was disabled with an **Undo** link.

### Fixed

- Saving a project no longer packs the atlas again, so exporting right after saving starts at once instead of waiting for the atlas to be generated. Saving the project to another folder reads the smart folders again, but packs only if the images changed.
- The app no longer replaces the `output` of a project with `atlas` when it opens it, so a project made for the command line keeps exporting to the same place after it is saved from the app.

### Changed

- Exporting a project that was never saved asks to save it with a dialog that says why: the atlas is written next to the project.
- The app names the exported atlas and data files after the project (`hero.pixp` exports `hero.png` and `hero.json`) instead of `atlas`, so two projects in the same folder no longer overwrite each other. Saving the project under another name, or renaming the project file, renames the export too, unless the project sets its own `output`. Projects saved before keep exporting to `atlas`.

## [0.1.2] - 2026-12-11

### Fixed

- The app no longer freezes when a smart folder is on a slow or remote disk, such as a WSL2 folder opened from Windows. Folders are now read in the background, so the window stays responsive while they are scanned.
- Reading a smart folder is several times faster: the folder is walked once and every image is no longer opened just to check its size and date, which is very slow on network and WSL2 paths.
- Packing again after a change to the settings no longer reads every image from disk again: images that did not change are kept in memory.
- Images are read from disk in one go, which is faster on network and WSL2 paths.

### Changed

- A smart folder that is still being read shows "Scanning…" instead of an empty list.
- Sprite outlines in the atlas preview now have a diagonal line from corner to corner, so sprites that touch each other are easier to tell apart.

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
