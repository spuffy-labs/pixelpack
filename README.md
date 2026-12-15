<p align="center">
  <img alt="PixelPack" src="docs/images/hero.svg" width="900">
</p>

<p align="center">
  <strong>A simple, reliable texture atlas packer for game developers.</strong><br>
  Turn a folder of sprites into a tidy atlas, ready to drop into your engine.
</p>

<p align="center">
  <a href="https://github.com/spuffy-labs/pixelpack/releases"><img alt="Download PixelPack" src="https://img.shields.io/badge/Download-Windows%20%C2%B7%20Linux-F838A0?style=for-the-badge&logo=github&logoColor=white"></a>
  <a href="docs/gui.md"><img alt="Use the app" src="https://img.shields.io/badge/Desktop%20app-101646?style=for-the-badge"></a>
  <a href="docs/cli.md"><img alt="Use the command line" src="https://img.shields.io/badge/Command%20line-101646?style=for-the-badge"></a>
</p>

<p align="center">
  <a href="https://pixelpack.spuffy.dev"><img alt="Website" src="https://img.shields.io/badge/website-pixelpack.spuffy.dev-F838A0"></a>
  <a href="https://github.com/spuffy-labs/pixelpack/actions/workflows/ci.yml"><img alt="Build status" src="https://img.shields.io/github/actions/workflow/status/spuffy-labs/pixelpack/ci.yml?label=build"></a>
  <a href="https://github.com/spuffy-labs/pixelpack/releases"><img alt="Latest release" src="https://img.shields.io/github/v/release/spuffy-labs/pixelpack?color=F838A0"></a>
  <a href="LICENSE"><img alt="MIT license" src="https://img.shields.io/badge/license-MIT-68A8F0"></a>
  <img alt="Linux and Windows" src="https://img.shields.io/badge/platform-Linux%20%7C%20Windows-lightgrey">
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="docs/images/gui-light.png">
    <img alt="PixelPack packing 148 sprites into a single 379×406 atlas" src="docs/images/gui-dark.png" width="900">
  </picture>
</p>

<details>
  <summary>🌗 See both themes</summary>
  <p align="center">
    <img alt="PixelPack in the light theme" src="docs/images/gui-light.png" width="440">
    <img alt="PixelPack in the dark theme" src="docs/images/gui-dark.png" width="440">
  </p>
</details>

## ✨ Pack once. Use it everywhere.

PixelPack turns folders of images into compact texture atlases, and it does it while you watch. Change a setting, replace a sprite on disk, and the atlas repacks instantly. When it looks right, export.

<table>
  <tr>
    <td width="33%" valign="top">
      <img src="docs/images/icons/preview.svg" alt="" width="48"><br>
      <b>Live preview</b><br>
      Every change repacks in the background. Hover a sprite to inspect it, zoom in, check the numbers.
    </td>
    <td width="33%" valign="top">
      <img src="docs/images/icons/packing.svg" alt="" width="48"><br>
      <b>Tight packing</b><br>
      Smart algorithms, optional rotation and outline-based placement fit more sprites into less texture memory.
    </td>
    <td width="33%" valign="top">
      <img src="docs/images/icons/folders.svg" alt="" width="48"><br>
      <b>Smart folders</b><br>
      Drop a folder in and it is tracked. Add, rename or edit files and the atlas follows.
    </td>
  </tr>
  <tr>
    <td valign="top">
      <img src="docs/images/icons/duplicates.svg" alt="" width="48"><br>
      <b>Duplicate-proof</b><br>
      Identical, mirrored and rotated sprites are stored once and reused.
    </td>
    <td valign="top">
      <img src="docs/images/icons/nine-slice.svg" alt="" width="48"><br>
      <b>Built-in 9-slice editor</b><br>
      Mark 9-slice borders on a sprite and shrink the stretchy middle without changing how it looks.
    </td>
    <td valign="top">
      <img src="docs/images/icons/reproducible.svg" alt="" width="48"><br>
      <b>Reproducible</b><br>
      Same input, same bytes. Safe for version control and build pipelines.
    </td>
  </tr>
</table>

## 🎮 Works with your engine

Export the data file your game already knows how to read.

| Engine or library | Format |
|---|---|
| Phaser, PixiJS and compatible loaders | JSON |
| Godot 4 | Ready-to-use resources |
| Spine, libGDX | Atlas file |
| Starling, OpenFL, HaxeFlixel | Sparrow XML |
| Cocos2d-x | Property list |

Prefer your own pipeline? The PixelPack JSON carries everything: trimming, rotation, 9-slices and polygon meshes. See all the [export formats](docs/data-formats.md).

## 🖥️ App or command line

Use the desktop app to tune an atlas by eye, then save it as a project file. The command line packs the very same project in your build script or CI, with identical results.

```bash
pixelpack pack sprites ui/icons -o build/atlas --max-size 2048 --padding 2
pixelpack pack -p hero.pixp
```

## 📦 Download

Grab the latest build for **Linux** or **Windows** from the [Releases](https://github.com/spuffy-labs/pixelpack/releases) page, unpack it and run `pixelpack-gui` from the `bin` folder. No installer, no account. The same folder has `pixelpack`, the command-line tool.

On Windows, SmartScreen may warn that the publisher is unknown, because PixelPack is not code-signed yet. Choose **More info**, then **Run anyway**.

On Linux the app needs a distribution with glibc 2.31 or newer, X11 (Wayland works through XWayland) and OpenGL 3.3. File dialogs use `zenity` or `kdialog` when one is installed; without them, the app asks you to type the path.

## 🛠️ Build from source

You need CMake 3.31+, Ninja and Clang 19+.

```bash
git clone --recurse-submodules https://github.com/spuffy-labs/pixelpack.git
cd pixelpack
cmake --preset release
cmake --build --preset build-release
ctest --preset test-release
```

Build notes for Linux and Windows are in [CONTRIBUTING.md](CONTRIBUTING.md).

## 💖 Contributing

Bug reports and ideas are welcome. PixelPack has a single maintainer, so please read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request, and see the [changelog](CHANGELOG.md) for what changed in each release.

## 📄 License

PixelPack is released under the [MIT License](LICENSE). Third-party libraries and fonts keep their own licenses, included with every download.

The sprites in the screenshots are [Pixel Shmup](https://kenney.nl/assets/pixel-shmup) by [Kenney](https://kenney.nl), released under CC0.

---

<p align="center">
  <b>Made by <a href="https://spuffy.dev">Spuffy</a></b><br>
  I'm a full-time developer who writes open source in my spare time, mostly in C++.<br>
  PixelPack is free for everyone. If it helped you, a coffee is always appreciated.
</p>

<p align="center">
  <a href="https://spuffy.dev"><img alt="More from Spuffy" src="https://img.shields.io/badge/More%20from%20Spuffy-spuffy.dev-101646?style=for-the-badge"></a>
  <a href="https://buymeacoffee.com/spuffy"><img alt="Buy me a coffee" src="https://img.shields.io/badge/Buy%20me%20a%20coffee-FFDD88?style=for-the-badge&logo=buymeacoffee&logoColor=black"></a>
</p>
