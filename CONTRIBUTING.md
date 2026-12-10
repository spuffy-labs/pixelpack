# Contributing to PixelPack

Thanks for your interest! PixelPack is free and open source, and it is maintained by one person in their spare time. Bug reports, ideas, documentation fixes and code are all welcome, with a few ground rules so that nobody's time is wasted.

## How the project works

- **One maintainer.** Replies and reviews can take a while, and there are no guaranteed response times.
- **Not every idea fits.** PixelPack aims to stay focused and reliable. A feature can be declined even when it is well implemented. Please do not take it personally.
- **Talk before you code.** For anything bigger than a small fix, open an issue first so we can agree on the approach. A pull request that arrives without a discussion may be closed.
- **You are free to fork.** The [MIT License](LICENSE) lets you adapt PixelPack to your own needs without asking.

## Reporting bugs and asking for features

Open an [issue](https://github.com/spuffy-labs/pixelpack/issues/new/choose). For a bug, the most useful report has the PixelPack version (`pixelpack --version`), your operating system, the steps to reproduce it and, if you can, a small project file with a few sprites. For a feature, describe the problem you are trying to solve, not only the solution you have in mind. For a security problem, see [SECURITY.md](SECURITY.md) instead.

## Building

You need CMake 3.31+, Ninja and Clang 19+.

```bash
git clone --recurse-submodules https://github.com/spuffy-labs/pixelpack.git
cd pixelpack
cmake --preset debug
cmake --build --preset build-debug
ctest --preset test-debug
```

The `release` and `build-release` presets build an optimized version, and `test-release` runs its tests. Pass `-DPIXELPACK_BUILD_GUI=OFF` to build only the command-line tool.

**Linux:** the app needs the X11 development packages. On Debian and Ubuntu:

```bash
sudo apt install libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
```

**Windows:** build from a Visual Studio developer prompt, with the Clang that ships with Visual Studio (the "C++ Clang tools" component, in `VC\Tools\Llvm\x64\bin`) first in `PATH`. The MSVC standard library only accepts the Clang version it was released with.

To create a package (`.tar.gz` on Linux, `.zip` on Windows) after a release build: `cpack --preset package-release`.

## Project layout

| Path | Content |
|---|---|
| `src/core/` | Library: `packing`, `image`, `exporter`, `project`, `pipeline`, `texture` |
| `src/cli/` | Command-line tool |
| `src/gui/` | Desktop app: `app`, `panels`, `shell`, `widgets`, `platform` |
| `tests/` | Automated tests, in the same folders as the code they cover |
| `docs/` | User documentation |
| `external/` | Third-party libraries (Git submodules) |
| `third_party/` | Vendored single-header libraries, fonts and their licenses |

Sources live in folders named after a concept. Includes are relative to `src/` (`#include "core/packing/packer.hpp"`). The build files (`CMakeLists.txt`) are in the parent folders (`src/`, `tests/`) and list the sources.

## Code style

The code is C++26. Please follow the style of the files around yours. The main rules:

- `camelCase` for variables, members and parameters; `PascalCase` for functions, types and lambdas; `kMixedCase` for `constexpr` constants; enumerators in `camelCase`.
- Booleans start with `is`, `has`, `can`, `should` or `was`.
- Opening braces on their own line, always braces, no single-line blocks, early returns.
- `[[nodiscard]]` on functions that return a value, `const` on parameters that are not modified, `noexcept` on functions that cannot throw.
- `struct` for plain data, `class` for anything with private state or invariants.
- Write self-explanatory code instead of comments.
- Function templates are declared in the header and defined in a `.tpp` file next to it.

## Adding a setting

Settings that are a number, an on/off switch or a named choice (`--scale`, `--rotate`, `--trim-mode`) are described once, in the table in [src/core/project/settings.cpp](src/core/project/settings.cpp): the key, the help text, the valid range and the field they change. The command-line option, the project file key and the saving all come from that row, so there is nothing else to wire up. Add the key to [docs/cli.md](docs/cli.md) too: a test fails when a setting is not documented.

The order of the table is the order the settings are applied, so a setting that depends on another (`max-width` on `max-size`) comes after it.

## Tests

Add or update tests for behavior you change. They live in `tests/`, mirroring `src/`, and use [doctest](https://github.com/doctest/doctest). The output must stay deterministic: the golden files in `tests/golden/` must not change unless the change is intended.

## Pull requests

Small fixes, such as a typo, a documentation improvement or an obvious bug with a clear fix, can go straight to a pull request. For anything else, open an issue first and wait for a go-ahead.

1. Fork the repository and create a branch.
2. Keep the change focused: one fix or feature per pull request.
3. Make sure the build and `ctest` pass on your platform. CI checks Linux and Windows.
4. Describe what changed and why, and update the documentation and [CHANGELOG.md](CHANGELOG.md) when users can see the difference.

By contributing, you agree that your work is released under the [MIT License](LICENSE).
