#!/usr/bin/env python3
"""Convert Google's OFL Google Sans Latin glyphs into UEFI HII font packages."""

import math
import struct
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


ROOT = Path(__file__).resolve().parents[1]
FONT_PATH = ROOT / "Library/BootLib/Resources/GoogleSans-Variable.ttf"
OUTPUT_PATH = ROOT / "Library/BootLib/GoogleSansFontPackages.h"
FONT_FAMILY = "Google Sans"
FONT_SIZES = (35, 40, 50)
GLYPHS = range(0x20, 0x7F)


def bitmap_for_glyph(font, char, font_size, baseline):
    advance = max(1, math.ceil(font.getlength(char)))
    width = max(1, advance)
    image = Image.new("L", (width, font_size), 0)
    draw = ImageDraw.Draw(image)
    draw.text((0, baseline), char, font=font, fill=255, anchor="ls")

    row_bytes = (width + 7) // 8
    bitmap = bytearray(row_bytes * font_size)
    for y in range(font_size):
        for x in range(width):
            if image.getpixel((x, y)) >= 128:
                bitmap[y * row_bytes + x // 8] |= 0x80 >> (x % 8)
    return width, advance, bytes(bitmap)


def font_package(font_size):
    raster_size = round(font_size * 0.95)
    font = ImageFont.truetype(str(FONT_PATH), raster_size)
    axes = font.get_variation_axes()
    if axes:
        defaults = [axis["default"] for axis in axes]
        for i, axis in enumerate(axes):
            if axis["name"] == b"Weight":
                defaults[i] = 600 if font_size == 50 else 500
        font.set_variation_by_axes(defaults)

    max_descender = max(
        max(font.getbbox(chr(codepoint), anchor="ls")[3], 0)
        for codepoint in GLYPHS
    )
    baseline = font_size - max_descender
    family = FONT_FAMILY.encode("utf-16le") + b"\0\0"
    cell = struct.pack("<HHhhh", font_size, font_size, 0, 0, font_size)
    header_size = 4 + 4 + 4 + len(cell) + 4 + len(family)

    glyph_blocks = bytearray()
    current_codepoint = 1
    for codepoint in GLYPHS:
        char = chr(codepoint)
        if codepoint > current_codepoint:
            glyph_blocks += struct.pack(
                "<BH", 0x21, codepoint - current_codepoint
            )  # GIBT_SKIP2
        width, advance, bitmap = bitmap_for_glyph(
            font, char, font_size, baseline
        )
        glyph_cell = struct.pack("<HHhhh", width, font_size, 0, 0, advance)
        glyph_blocks += b"\x10" + glyph_cell + bitmap  # GIBT_GLYPH
        current_codepoint = codepoint + 1
    glyph_blocks += b"\x00"  # GIBT_END

    package_length = header_size + len(glyph_blocks)
    package_header = struct.pack("<I", (0x05 << 24) | package_length)
    package = (
        package_header
        + struct.pack("<II", header_size, header_size)
        + cell
        + struct.pack("<I", 0)  # normal style
        + family
        + glyph_blocks
    )
    return struct.pack("<I", len(package) + 4) + package


def main():
    with OUTPUT_PATH.open("w", encoding="ascii") as output:
        output.write("/* Generated from Google Sans under SIL OFL 1.1. */\n")
        output.write("#ifndef _GOOGLE_SANS_FONT_PACKAGES_H_\n")
        output.write("#define _GOOGLE_SANS_FONT_PACKAGES_H_\n\n")
        for font_size in FONT_SIZES:
            package = font_package(font_size)
            output.write(
                f"STATIC CONST UINT32 mGoogleSansFont{font_size}Package[] = {{\n"
            )
            padded = package + b"\0" * ((-len(package)) % 4)
            words = struct.unpack("<" + "I" * (len(padded) // 4), padded)
            for i in range(0, len(words), 6):
                output.write(
                    "  " + ", ".join(f"0x{word:08x}U" for word in words[i : i + 6])
                    + ",\n"
                )
            output.write("};\n\n")
        output.write("#endif\n")


if __name__ == "__main__":
    main()
