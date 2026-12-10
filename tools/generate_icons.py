"""Render the PixelPack icon from its SVG source into the PNG and ICO files used by the build.

Requires `rsvg-convert` (librsvg) on the PATH.
"""

import argparse
import struct
import subprocess
from pathlib import Path

ICON_DIRECTORY = Path(__file__).resolve().parent.parent / "src" / "gui" / "assets" / "icon"
WINDOW_SIZES = (32, 64, 256)
ICO_SIZES = (16, 24, 32, 48, 64, 128, 256)
ICO_HEADER = struct.Struct("<HHH")
ICO_ENTRY = struct.Struct("<BBBBHHII")


def render(svg: Path, size: int) -> bytes:
    command = ["rsvg-convert", "--width", str(size), "--height", str(size), "--format", "png", str(svg)]
    return subprocess.run(command, check=True, capture_output=True).stdout


def build_ico(images: list[tuple[int, bytes]]) -> bytes:
    offset = ICO_HEADER.size + ICO_ENTRY.size * len(images)
    header = ICO_HEADER.pack(0, 1, len(images))
    entries = b""
    payload = b""

    for size, png in images:
        dimension = 0 if size >= 256 else size
        entries += ICO_ENTRY.pack(dimension, dimension, 0, 0, 1, 32, len(png), offset + len(payload))
        payload += png

    return header + entries + payload


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--directory", type=Path, default=ICON_DIRECTORY, help="directory holding icon.svg")
    arguments = parser.parse_args()
    svg = arguments.directory / "icon.svg"

    for size in WINDOW_SIZES:
        (arguments.directory / f"icon-{size}.png").write_bytes(render(svg, size))

    ico = build_ico([(size, render(svg, size)) for size in ICO_SIZES])
    (arguments.directory / "icon.ico").write_bytes(ico)


if __name__ == "__main__":
    main()
