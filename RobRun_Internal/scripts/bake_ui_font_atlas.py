#!/usr/bin/env python3
"""Bake installed Segoe UI into a bounded, self-contained C++ coverage atlas."""

from __future__ import annotations

import argparse
import ctypes
from ctypes import wintypes
import hashlib
import os
from pathlib import Path
import sys

from PIL import Image


FONT_SIZE = 16
CELL_WIDTH = 32
CELL_HEIGHT = 32
COLUMNS = 16
ROWS_PER_WEIGHT = 7
WIDTH = COLUMNS * CELL_WIDTH
HEIGHT = ROWS_PER_WEIGHT * 2 * CELL_HEIGHT
# Keep the layout metrics in logical pixels and retain coverage for enlarged text.
TEXTURE_SCALE = 2
TEXTURE_WIDTH = WIDTH * TEXTURE_SCALE
TEXTURE_HEIGHT = HEIGHT * TEXTURE_SCALE
FIRST_CODEPOINT = 32
GLYPH_COUNT = 95
WEIGHTS = ((600, "Semibold", "seguisb.ttf"), (400, "Regular", "segoeui.ttf"))


class TextMetric(ctypes.Structure):
    _fields_ = (
        [(name, wintypes.LONG) for name in (
            "height", "ascent", "descent", "internal_leading", "external_leading",
            "average_width", "maximum_width", "weight", "overhang", "aspect_x", "aspect_y")]
        + [(name, wintypes.WCHAR) for name in ("first_char", "last_char", "default_char", "break_char")]
        + [(name, wintypes.BYTE) for name in ("italic", "underlined", "struck_out", "pitch", "charset")]
    )


class BitmapInfoHeader(ctypes.Structure):
    _fields_ = [
        ("size", wintypes.DWORD), ("width", wintypes.LONG), ("height", wintypes.LONG),
        ("planes", wintypes.WORD), ("bit_count", wintypes.WORD),
        ("compression", wintypes.DWORD), ("image_size", wintypes.DWORD),
        ("x_resolution", wintypes.LONG), ("y_resolution", wintypes.LONG),
        ("colors_used", wintypes.DWORD), ("colors_important", wintypes.DWORD),
    ]


def win32_gdi():
    gdi = ctypes.WinDLL("gdi32", use_last_error=True)
    signatures = {
        "CreateCompatibleDC": ([wintypes.HDC], wintypes.HDC),
        "CreateDIBSection": ([wintypes.HDC, ctypes.POINTER(BitmapInfoHeader), wintypes.UINT,
                              ctypes.POINTER(ctypes.c_void_p), wintypes.HANDLE, wintypes.DWORD], wintypes.HANDLE),
        "CreateFontW": ([ctypes.c_int] * 5 + [wintypes.DWORD] * 8 + [wintypes.LPCWSTR], wintypes.HANDLE),
        "SelectObject": ([wintypes.HDC, wintypes.HANDLE], wintypes.HANDLE),
        "GetTextMetricsW": ([wintypes.HDC, ctypes.POINTER(TextMetric)], wintypes.BOOL),
        "GetTextExtentPoint32W": ([wintypes.HDC, wintypes.LPCWSTR, ctypes.c_int,
                                    ctypes.POINTER(wintypes.SIZE)], wintypes.BOOL),
        "TextOutW": ([wintypes.HDC, ctypes.c_int, ctypes.c_int, wintypes.LPCWSTR, ctypes.c_int], wintypes.BOOL),
        "SetBkMode": ([wintypes.HDC, ctypes.c_int], ctypes.c_int),
        "SetTextColor": ([wintypes.HDC, wintypes.COLORREF], wintypes.COLORREF),
        "GdiFlush": ([], wintypes.BOOL),
        "DeleteObject": ([wintypes.HANDLE], wintypes.BOOL),
        "DeleteDC": ([wintypes.HDC], wintypes.BOOL),
    }
    for name, (arguments, result) in signatures.items():
        function = getattr(gdi, name)
        function.argtypes = arguments
        function.restype = result
    return gdi


def require(value, operation):
    if not value:
        raise OSError(ctypes.get_last_error(), operation)
    return value


def rasterize(supersample):
    """Retain native 16px metrics; render baseline-aligned coverage at higher resolution."""
    gdi = win32_gdi()
    dc = require(gdi.CreateCompatibleDC(None), "CreateCompatibleDC")
    bitmap = None
    old_bitmap = None
    old_font = None
    fonts = []
    all_metrics = []
    line_heights = []
    try:
        width, height = WIDTH * supersample, HEIGHT * supersample
        info = BitmapInfoHeader()
        info.size = ctypes.sizeof(info)
        info.width, info.height = width, -height
        info.planes, info.bit_count = 1, 32
        pixels = ctypes.c_void_p()
        bitmap = require(gdi.CreateDIBSection(dc, ctypes.byref(info), 0, ctypes.byref(pixels), None, 0),
                         "CreateDIBSection")
        require(pixels.value, "CreateDIBSection pixels")
        old_bitmap = require(gdi.SelectObject(dc, bitmap), "SelectObject bitmap")
        ctypes.memset(pixels, 0, width * height * 4)
        require(gdi.SetBkMode(dc, 1), "SetBkMode")
        if gdi.SetTextColor(dc, 0x00FFFFFF) == 0xFFFFFFFF:
            raise OSError("SetTextColor")
        for weight_index, (weight, _, _) in enumerate(WEIGHTS):
            base_font = require(gdi.CreateFontW(-FONT_SIZE, 0, 0, 0, weight, 0, 0, 0,
                                               1, 0, 0, 4, 34, "Segoe UI"), "CreateFontW base")
            fonts.append(base_font)
            high_font = require(gdi.CreateFontW(-FONT_SIZE * supersample, 0, 0, 0, weight, 0, 0, 0,
                                               1, 0, 0, 4, 34, "Segoe UI"), "CreateFontW supersampled")
            fonts.append(high_font)
            previous = require(gdi.SelectObject(dc, base_font), "SelectObject base font")
            if old_font is None:
                old_font = previous
            base = TextMetric()
            require(gdi.GetTextMetricsW(dc, ctypes.byref(base)), "GetTextMetricsW base")
            if not 4 < base.height < CELL_HEIGHT - 2:
                raise ValueError(f"Native line height {base.height} does not fit atlas cells")
            line_heights.append(base.height)
            metrics = []
            for index in range(GLYPH_COUNT):
                size = wintypes.SIZE()
                character = chr(FIRST_CODEPOINT + index)
                require(gdi.GetTextExtentPoint32W(dc, character, 1, ctypes.byref(size)),
                        "GetTextExtentPoint32W")
                advance = max(2, size.cx)
                draw_width = min(advance + 2, CELL_WIDTH - 2)
                x = index % COLUMNS * CELL_WIDTH + 1
                y = (index // COLUMNS + weight_index * ROWS_PER_WEIGHT) * CELL_HEIGHT + 1
                metrics.append((x / WIDTH, y / HEIGHT, (x + draw_width) / WIDTH,
                                (y + base.height) / HEIGHT, draw_width, advance))
            require(gdi.SelectObject(dc, high_font), "SelectObject supersampled font")
            high = TextMetric()
            require(gdi.GetTextMetricsW(dc, ctypes.byref(high)), "GetTextMetricsW supersampled")
            for index in range(GLYPH_COUNT):
                x = (index % COLUMNS * CELL_WIDTH + 1) * supersample
                y = ((index // COLUMNS + weight_index * ROWS_PER_WEIGHT) * CELL_HEIGHT + 1) * supersample
                y += base.ascent * supersample - high.ascent
                require(gdi.TextOutW(dc, x, y, chr(FIRST_CODEPOINT + index), 1), "TextOutW")
            all_metrics.append(metrics)
        require(gdi.GdiFlush(), "GdiFlush")
        raw = ctypes.string_at(pixels, width * height * 4)
        image = Image.frombytes("RGB", (width, height), raw, "raw", "BGRX").getchannel("G")
        image = image.resize((TEXTURE_WIDTH, TEXTURE_HEIGHT), Image.Resampling.LANCZOS)
        # This unused cell supplies a solid texel isolated from all glyph coverage.
        patch = (0, 6 * CELL_HEIGHT, 24, 6 * CELL_HEIGHT + 24)
        image.paste(255, tuple(value * TEXTURE_SCALE for value in patch))
        return image, all_metrics, line_heights
    finally:
        if old_font:
            gdi.SelectObject(dc, old_font)
        if old_bitmap:
            gdi.SelectObject(dc, old_bitmap)
        for font in fonts:
            gdi.DeleteObject(font)
        if bitmap:
            gdi.DeleteObject(bitmap)
        gdi.DeleteDC(dc)


def encode(coverage):
    """High-bit packets repeat 3..130 bytes; other packets copy 1..128 bytes."""
    result = bytearray()
    position = 0
    while position < len(coverage):
        run = 1
        while run < 130 and position + run < len(coverage) and coverage[position + run] == coverage[position]:
            run += 1
        if run >= 3:
            result.extend((0x80 | (run - 3), coverage[position]))
            position += run
            continue
        start = position
        position += run
        while position < len(coverage) and position - start < 128:
            if (position + 2 < len(coverage)
                    and coverage[position] == coverage[position + 1] == coverage[position + 2]):
                break
            position += 1
        literal = coverage[start:position]
        result.append(len(literal) - 1)
        result.extend(literal)
    return bytes(result)


def decode(encoded):
    coverage = bytearray()
    position = 0
    while position < len(encoded):
        control = encoded[position]
        position += 1
        if control & 0x80:
            count = (control & 0x7F) + 3
            if position == len(encoded):
                raise ValueError("Truncated repeat packet")
            coverage.extend(bytes((encoded[position],)) * count)
            position += 1
        else:
            count = control + 1
            if position + count > len(encoded):
                raise ValueError("Truncated literal packet")
            coverage.extend(encoded[position:position + count])
            position += count
        if len(coverage) > TEXTURE_WIDTH * TEXTURE_HEIGHT:
            raise ValueError("Coverage exceeds atlas bounds")
    if len(coverage) != TEXTURE_WIDTH * TEXTURE_HEIGHT:
        raise ValueError("Coverage does not fill atlas")
    return bytes(coverage)


def float_literal(value):
    text = format(float(value), ".9g")
    if "." not in text and "e" not in text:
        text += ".0"
    return text + "f"


def make_header(encoded, metrics, line_heights, supersample, provenance):
    lines = [
        "#pragma once", "// Generated by scripts/bake_ui_font_atlas.py; do not edit coverage or metrics.",
        f"// Segoe UI, {FONT_SIZE}px native metrics, {supersample}x supersampled grayscale coverage.",
        *["// " + item for item in provenance],
        "#include <algorithm>", "#include <array>", "#include <cstddef>", "#include <cstdint>",
        "#include <new>", "#include <vector>", "", "namespace rr::ui_font {", "",
        "struct GlyphMetric { float u0, v0, u1, v1, drawW, advance; };",
        f"inline constexpr int kWidth = {TEXTURE_WIDTH};", f"inline constexpr int kHeight = {TEXTURE_HEIGHT};",
        f"inline constexpr int kFirstCodepoint = {FIRST_CODEPOINT};",
        f"inline constexpr std::size_t kGlyphCount = {GLYPH_COUNT};",
        f"inline constexpr float kLineHeight = {float_literal(line_heights[0])};",
        f"inline constexpr float kRegularLineHeight = {float_literal(line_heights[1])};",
        f"inline constexpr float kWhiteU = {float_literal(12 / WIDTH)};",
        f"inline constexpr float kWhiteV = {float_literal((6 * CELL_HEIGHT + 12) / HEIGHT)};", "",
    ]
    for (_, name, _), glyphs in zip(WEIGHTS, metrics):
        lines.append(f"inline constexpr std::array<GlyphMetric, kGlyphCount> k{name}Glyphs{{{{")
        for index, glyph in enumerate(glyphs):
            lines.append("    {" + ", ".join(float_literal(value) for value in glyph) + "}, // "
                         + str(FIRST_CODEPOINT + index))
        lines.extend(("}};", ""))
    lines.extend(("namespace detail {", f"inline constexpr std::array<std::uint8_t, {len(encoded)}> kCoverageRle{{{{"))
    for position in range(0, len(encoded), 24):
        lines.append("    " + ",".join(f"0x{value:02X}" for value in encoded[position:position + 24]) + ",")
    lines.extend(("}};", "} // namespace detail", "", "inline bool BuildPixels(std::vector<std::uint32_t>& pixels) {",
                  "    constexpr std::size_t count = static_cast<std::size_t>(kWidth) * kHeight;",
                  "    try { pixels.assign(count, 0x00FFFFFFu); }",
                  "    catch (const std::bad_alloc&) { pixels.clear(); return false; }",
                  "    const auto& encoded = detail::kCoverageRle;", "    std::size_t input = 0, output = 0;",
                  "    const auto fail = [&pixels]() { pixels.clear(); return false; };",
                  "    while (input < encoded.size()) {", "        const auto control = encoded[input++];",
                  "        const std::size_t length = (control & 0x80u) ? (control & 0x7Fu) + 3u : control + 1u;",
                  "        if (length > count - output) return fail();", "        if (control & 0x80u) {",
                  "            if (input == encoded.size()) return fail();",
                  "            const auto color = 0x00FFFFFFu | (static_cast<std::uint32_t>(encoded[input++]) << 24);",
                  "            std::fill_n(pixels.begin() + static_cast<std::ptrdiff_t>(output), length, color);",
                  "            output += length;", "        } else {",
                  "            if (length > encoded.size() - input) return fail();",
                  "            for (std::size_t index = 0; index < length; ++index)",
                  "                pixels[output++] = 0x00FFFFFFu | (static_cast<std::uint32_t>(encoded[input++]) << 24);",
                  "        }", "    }", "    if (output != count) return fail();", "    return true;", "}",
                  "", "} // namespace rr::ui_font", ""))
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path(__file__).resolve().parents[1] / "src" / "ui_font_atlas.h")
    parser.add_argument("--supersample", type=int, choices=(2, 4, 8), default=4)
    parser.add_argument("--check", action="store_true", help="verify the saved header without rewriting it")
    parser.add_argument("--preview", type=Path, help="optionally write the grayscale atlas as a PNG")
    args = parser.parse_args()
    if sys.platform != "win32":
        parser.error("Regeneration requires Windows GDI and installed Segoe UI fonts")
    font_directory = Path(os.environ.get("WINDIR", "C:/Windows")) / "Fonts"
    provenance = []
    for _, name, filename in WEIGHTS:
        path = font_directory / filename
        provenance.append(f"{name}: {filename}, SHA256 {hashlib.sha256(path.read_bytes()).hexdigest()}")
    image, metrics, line_heights = rasterize(args.supersample)
    coverage = image.tobytes()
    encoded = encode(coverage)
    if decode(encoded) != coverage:
        raise ValueError("Coverage RLE failed a lossless round trip")
    if not any(0 < value < 255 for value in coverage):
        raise ValueError("Rasterization produced no antialiased coverage")
    header = make_header(encoded, metrics, line_heights, args.supersample, provenance)
    if args.check:
        if args.output.read_text(encoding="utf-8") != header:
            raise ValueError(f"Generated content differs from {args.output}")
    else:
        args.output.write_text(header, encoding="utf-8", newline="\n")
    if args.preview:
        image.save(args.preview)
    print(f"{'Verified' if args.check else 'Generated'} {args.output}: {TEXTURE_WIDTH}x{TEXTURE_HEIGHT}, "
          f"{GLYPH_COUNT} glyphs per weight, line heights {line_heights}, {len(encoded)} RLE bytes")


if __name__ == "__main__":
    main()
