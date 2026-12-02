#!/usr/bin/env python3
"""
tools/png_to_bitmap.py — Convert PNG image to MicroPython bytearray

Usage:
    python png_to_bitmap.py image.png --key p00
    python png_to_bitmap.py *.png          (batch, auto-names)
    python png_to_bitmap.py image.png --output images.py

Outputs a dict entry compatible with images.py:
    'p00': bytearray(b'...')

Requirements:
    pip install Pillow
"""

import argparse
import sys
from pathlib import Path
from PIL import Image


def png_to_mono_hlsb(image_path: Path, width: int = 128, height: int = 64) -> bytes:
    """Convert image to MONO_HLSB bytearray (MicroPython framebuf format)."""
    img = Image.open(image_path).convert('1')   # 1-bit monochrome
    img = img.resize((width, height), Image.LANCZOS)

    buf = bytearray(width * height // 8)
    for y in range(height):
        for x in range(width):
            px = img.getpixel((x, y))
            # MONO_HLSB: MSB first, bit 7 = leftmost pixel of each byte
            byte_idx = (y * width + x) // 8
            bit_idx  = 7 - (x % 8)
            if px:
                buf[byte_idx] |= (1 << bit_idx)
    return bytes(buf)


def format_bytearray(key: str, data: bytes) -> str:
    hex_str = ''.join(f'\\x{b:02x}' for b in data)
    return f"    '{key}': bytearray(b'{hex_str}'),\n"


def format_c_progmem(key: str, data: bytes) -> str:
    symbol = f"BITMAP_{key.upper()}"
    rows = []
    for i in range(0, len(data), 16):
        chunk = ', '.join(f'0x{b:02X}' for b in data[i:i + 16])
        comma = ',' if i + 16 < len(data) else ''
        rows.append(f"    {chunk}{comma}")
    body = '\n'.join(rows)
    return f"const uint8_t {symbol}[{len(data)}] PROGMEM = {{\n{body}\n}};\n\n"


def main():
    parser = argparse.ArgumentParser(description='PNG → MicroPython bytearray or C PROGMEM array')
    parser.add_argument('images',  nargs='+', help='PNG file(s) to convert')
    parser.add_argument('--key',   help='Dict key / C symbol suffix (e.g. p00). Auto-derived from filename if omitted.')
    parser.add_argument('--format', choices=('py', 'c'), default='py', help='Output format: py (MicroPython) or c (PROGMEM)')
    parser.add_argument('--width', type=int, default=128)
    parser.add_argument('--height', type=int, default=64)
    parser.add_argument('--output', '-o', help='Write output to file (default: print to stdout)')
    args = parser.parse_args()

    entries = []
    for img_path_str in args.images:
        img_path = Path(img_path_str)
        if not img_path.exists():
            print(f"[skip] {img_path} not found", file=sys.stderr)
            continue

        key = args.key if args.key else img_path.stem.replace('-', '_')
        data = png_to_mono_hlsb(img_path, args.width, args.height)
        entry = format_c_progmem(key, data) if args.format == 'c' else format_bytearray(key, data)
        entries.append(entry)
        print(f"[ok] {img_path.name} → key='{key}'  bytes={len(data)}")

    if not entries:
        sys.exit(1)

    if args.format == 'c':
        output = "#pragma once\n#include <Arduino.h>\n\n" + "".join(entries)
    else:
        output = "paws = {\n" + "".join(entries) + "}\n"

    if args.output:
        out_path = Path(args.output)
        out_path.write_text(output, encoding='utf-8')
        print(f"\nWritten to {out_path}")
    else:
        print("\n--- images.py output ---")
        print(output)


if __name__ == '__main__':
    main()
