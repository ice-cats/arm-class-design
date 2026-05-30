#!/usr/bin/env python3
"""
sprite_converter.py - PNG to RGB565 C array converter for STM32

Usage:
    python sprite_converter.py --input INPUT.png --crop X,Y,W,H --output OUTPUT.c --name NAME [--flip-h] [--transparent R,G,B]

Examples:
    # Extract a sprite and generate C array
    python sprite_converter.py --input mario.png --crop 80,48,16,16 --output mario.c --name spr_mario

    # Extract with horizontal flip (for left-facing sprites)
    python sprite_converter.py --input mario.png --crop 80,48,16,16 --output mario_flip.c --name spr_mario_flip --flip-h

    # Extract with custom transparent color
    python sprite_converter.py --input tile.png --crop 0,0,16,16 --output tile.c --name spr_tile --transparent 0,0,0
"""

import argparse
import sys
from PIL import Image


SPRITE_TRANSPARENT = 0xF81F  # Magenta in RGB565


def rgba_to_rgb565(r, g, b, a, trans_rgb=None):
    """Convert RGBA to RGB565. Returns SPRITE_TRANSPARENT for transparent pixels."""
    if a < 128:
        return SPRITE_TRANSPARENT
    if trans_rgb is not None and (r, g, b) == trans_rgb:
        return SPRITE_TRANSPARENT
    r5 = (r >> 3) & 0x1F
    g6 = (g >> 2) & 0x3F
    b5 = (b >> 3) & 0x1F
    return (r5 << 11) | (g6 << 5) | b5


def extract_sprite(img, x, y, w, h, trans_rgb=None):
    """Extract sprite pixels as RGB565 list."""
    pixels = []
    for row in range(h):
        for col in range(w):
            r, g, b, a = img.getpixel((x + col, y + row))
            pixels.append(rgba_to_rgb565(r, g, b, a, trans_rgb))
    return pixels


def flip_h(pixels, w, h):
    """Horizontal flip."""
    result = []
    for row in range(h):
        for col in range(w):
            result.append(pixels[row * w + (w - 1 - col)])
    return result


def format_c_array(name, pixels):
    """Format as C array string."""
    lines = [f'const u16 {name}[] = {{']
    for i in range(0, len(pixels), 16):
        chunk = pixels[i:i + 16]
        hex_vals = ', '.join(f'0x{v:04X}' for v in chunk)
        lines.append(f'    {hex_vals},')
    lines.append('};')
    return '\n'.join(lines)


def main():
    parser = argparse.ArgumentParser(description='Convert PNG sprite to RGB565 C array')
    parser.add_argument('--input', required=True, help='Input PNG file')
    parser.add_argument('--crop', required=True, help='Crop region: X,Y,W,H')
    parser.add_argument('--output', required=True, help='Output C file')
    parser.add_argument('--name', required=True, help='C array name')
    parser.add_argument('--flip-h', action='store_true', help='Horizontal flip')
    parser.add_argument('--transparent', help='Transparent color as R,G,B')
    args = parser.parse_args()

    # Parse crop
    x, y, w, h = map(int, args.crop.split(','))

    # Parse transparent color
    trans_rgb = None
    if args.transparent:
        trans_rgb = tuple(map(int, args.transparent.split(',')))

    # Load and extract
    img = Image.open(args.input).convert('RGBA')
    pixels = extract_sprite(img, x, y, w, h, trans_rgb)

    if args.flip_h:
        pixels = flip_h(pixels, w, h)

    # Generate C code
    c_code = f'#include "assets.h"\n\n{format_c_array(args.name, pixels)}\n'

    with open(args.output, 'w') as f:
        f.write(c_code)

    # Stats
    non_trans = sum(1 for p in pixels if p != SPRITE_TRANSPARENT)
    print(f'Generated {args.name}: {w}x{h} = {len(pixels)} pixels ({non_trans} visible)')
    print(f'Output: {args.output}')


if __name__ == '__main__':
    main()
