#!/usr/bin/env python3
"""
generate_placeholder_assets.py - Generate assets.c with placeholder sprite data.

Produces recognizable placeholder patterns for each sprite:
  - Mario sprites: red body (0xF800) on transparent (0xF81F) background
  - Ground tile: brown (0xBC40) fill
  - Sky tile: light blue (0x87FF) fill
  - Coin sprites: yellow (0xFFE0) fill
  - Flag sprite: green (0x07E0) fill

Mario standing pixel layout (16x16, row-major):
  Rows 0-2:   all transparent (hat brim area)
  Row 3:      cols 5-10 red (hat brim)
  Row 4:      cols 4-11 red (hat top)
  Row 5:      cols 4-11 red (hat top)
  Row 6:      cols 3-12 red (face)
  Row 7:      cols 3-12 red (face)
  Row 8:      cols 4-11 red (body)
  Row 9:      cols 3-12 red (body + arms)
  Row 10:     cols 3-12 red (body + arms)
  Row 11:     cols 4-7 red, cols 8-11 red (legs gap)
  Row 12:     cols 3-7 red, cols 8-12 red (legs)
  Row 13:     cols 3-7 red, cols 8-12 red (legs)
  Row 14:     cols 3-6 red (shoe), cols 9-12 red (shoe)
  Row 15:     all transparent
"""

import sys
import os

T = 0xF81F   # transparent (magenta)
R = 0xF800   # red (mario body)
B = 0xBC40   # brown (ground)
S = 0x87FF   # light blue (sky)
Y = 0xFFE0   # yellow (coin)
G = 0x07E0   # green (flag)
K = 0x0000   # black (eyes/details)

# 16x16 standing mario template (row-major)
MARIO_STAND = [
#   0  1  2  3  4  5  6  7  8  9 10 11 12 13 14 15
    [T, T, T, T, T, T, T, T, T, T, T, T, T, T, T, T],  # row 0
    [T, T, T, T, T, T, T, T, T, T, T, T, T, T, T, T],  # row 1
    [T, T, T, T, T, R, R, R, R, R, T, T, T, T, T, T],  # row 2 - hat brim
    [T, T, T, T, R, R, R, R, R, R, R, T, T, T, T, T],  # row 3 - hat top
    [T, T, T, T, R, R, R, R, R, R, R, T, T, T, T, T],  # row 4 - hat top
    [T, T, T, R, R, R, R, R, R, R, R, R, T, T, T, T],  # row 5 - face
    [T, T, T, R, R, K, R, R, R, K, R, R, T, T, T, T],  # row 6 - face with eyes
    [T, T, T, R, R, R, R, R, R, R, R, R, T, T, T, T],  # row 7 - face
    [T, T, T, T, R, R, R, R, R, R, R, T, T, T, T, T],  # row 8 - body
    [T, T, R, R, R, R, R, R, R, R, R, R, R, T, T, T],  # row 9 - body+arms
    [T, T, R, R, R, R, R, R, R, R, R, R, R, T, T, T],  # row 10- body+arms
    [T, T, T, T, R, R, R, T, R, R, R, T, T, T, T, T],  # row 11- upper legs
    [T, T, T, R, R, R, R, T, R, R, R, R, T, T, T, T],  # row 12- lower legs
    [T, T, T, R, R, R, R, T, R, R, R, R, T, T, T, T],  # row 13- legs
    [T, T, R, R, R, R, T, T, T, R, R, R, R, T, T, T],  # row 14- shoes
    [T, T, T, T, T, T, T, T, T, T, T, T, T, T, T, T],  # row 15
]

# Walk frame 1: legs apart (stride right)
MARIO_WALK1 = [
    [T, T, T, T, T, T, T, T, T, T, T, T, T, T, T, T],
    [T, T, T, T, T, T, T, T, T, T, T, T, T, T, T, T],
    [T, T, T, T, T, R, R, R, R, R, T, T, T, T, T, T],
    [T, T, T, T, R, R, R, R, R, R, R, T, T, T, T, T],
    [T, T, T, T, R, R, R, R, R, R, R, T, T, T, T, T],
    [T, T, T, R, R, R, R, R, R, R, R, R, T, T, T, T],
    [T, T, T, R, R, K, R, R, R, K, R, R, T, T, T, T],
    [T, T, T, R, R, R, R, R, R, R, R, R, T, T, T, T],
    [T, T, T, T, R, R, R, R, R, R, R, T, T, T, T, T],
    [T, T, R, R, R, R, R, R, R, R, R, R, R, T, T, T],
    [T, T, R, R, R, R, R, R, R, R, R, R, R, T, T, T],
    [T, T, T, T, T, R, R, R, R, R, T, T, T, T, T, T],
    [T, T, T, T, R, R, R, T, T, R, R, R, T, T, T, T],
    [T, T, T, R, R, R, T, T, T, T, R, R, R, T, T, T],
    [T, T, R, R, R, T, T, T, T, T, T, R, R, R, T, T],
    [T, T, T, T, T, T, T, T, T, T, T, T, T, T, T, T],
]

# Walk frame 2: legs together (mid-stride)
MARIO_WALK2 = [
    [T, T, T, T, T, T, T, T, T, T, T, T, T, T, T, T],
    [T, T, T, T, T, T, T, T, T, T, T, T, T, T, T, T],
    [T, T, T, T, T, R, R, R, R, R, T, T, T, T, T, T],
    [T, T, T, T, R, R, R, R, R, R, R, T, T, T, T, T],
    [T, T, T, T, R, R, R, R, R, R, R, T, T, T, T, T],
    [T, T, T, R, R, R, R, R, R, R, R, R, T, T, T, T],
    [T, T, T, R, R, K, R, R, R, K, R, R, T, T, T, T],
    [T, T, T, R, R, R, R, R, R, R, R, R, T, T, T, T],
    [T, T, T, T, R, R, R, R, R, R, R, T, T, T, T, T],
    [T, T, R, R, R, R, R, R, R, R, R, R, R, T, T, T],
    [T, T, R, R, R, R, R, R, R, R, R, R, R, T, T, T],
    [T, T, T, T, T, R, R, R, R, R, T, T, T, T, T, T],
    [T, T, T, T, R, R, R, R, R, R, R, T, T, T, T, T],
    [T, T, T, T, R, R, R, R, R, R, R, T, T, T, T, T],
    [T, T, T, R, R, R, R, T, R, R, R, R, T, T, T, T],
    [T, T, T, T, T, T, T, T, T, T, T, T, T, T, T, T],
]

# Jump: legs tucked, arms up
MARIO_JUMP = [
    [T, T, T, T, T, T, T, T, T, T, T, T, T, T, T, T],
    [T, T, T, T, T, R, R, R, R, R, T, T, T, T, T, T],
    [T, T, T, T, R, R, R, R, R, R, R, T, T, T, T, T],
    [T, T, T, T, R, R, R, R, R, R, R, T, T, T, T, T],
    [T, T, T, R, R, R, R, R, R, R, R, R, T, T, T, T],
    [T, T, T, R, R, K, R, R, R, K, R, R, T, T, T, T],
    [T, T, T, R, R, R, R, R, R, R, R, R, T, T, T, T],
    [T, R, R, T, R, R, R, R, R, R, R, T, R, R, T, T],
    [T, R, R, R, R, R, R, R, R, R, R, R, R, R, T, T],
    [T, T, R, R, R, R, R, R, R, R, R, R, R, T, T, T],
    [T, T, T, T, R, R, R, R, R, R, R, T, T, T, T, T],
    [T, T, T, R, R, R, R, R, R, R, R, R, T, T, T, T],
    [T, T, T, R, R, R, R, T, R, R, R, R, T, T, T, T],
    [T, T, R, R, R, R, T, T, T, R, R, R, R, T, T, T],
    [T, T, T, T, T, T, T, T, T, T, T, T, T, T, T, T],
    [T, T, T, T, T, T, T, T, T, T, T, T, T, T, T, T],
]

def flat(grid):
    """Flatten 2D grid to 1D list."""
    return [px for row in grid for px in row]

def format_array(name, data, comment=""):
    """Format a const u16 C array."""
    lines = []
    if comment:
        lines.append(f"/* {comment} */")
    lines.append(f"const u16 {name}[{len(data)}] =")
    lines.append("{")
    for i in range(0, len(data), 16):
        chunk = data[i:i+16]
        hex_vals = ", ".join(f"0x{v:04X}" for v in chunk)
        comma = "," if i + 16 < len(data) else ""
        lines.append(f"    {hex_vals}{comma}")
    lines.append("};")
    return "\n".join(lines)

def generate_solid_tile(color, name, comment):
    """Generate a 16x16 solid color tile."""
    data = [color] * (16 * 16)
    return format_array(name, data, comment)

def generate_coin(frame, name, comment):
    """Generate a coin sprite with a simple pattern."""
    data = [T] * 256
    # Coin body: yellow circle-ish shape
    patterns = {
        0: [  # Frame 0: full coin
            (4, 5, 8), (5, 4, 10), (6, 3, 12), (7, 3, 12),
            (8, 3, 12), (9, 3, 12), (10, 4, 10), (11, 5, 8),
        ],
        1: [  # Frame 1: slightly narrower
            (4, 5, 8), (5, 5, 8), (6, 4, 10), (7, 4, 10),
            (8, 4, 10), (9, 4, 10), (10, 5, 8), (11, 5, 8),
        ],
        2: [  # Frame 2: narrow (edge-on)
            (4, 6, 7), (5, 6, 7), (6, 6, 7), (7, 6, 7),
            (8, 6, 7), (9, 6, 7), (10, 6, 7), (11, 6, 7),
        ],
    }
    for row, col_start, col_end in patterns.get(frame, patterns[0]):
        for col in range(col_start, col_end):
            data[row * 16 + col] = Y
    return format_array(name, data, comment)

def generate_flag(name, comment):
    """Generate a 16x32 flag sprite."""
    data = [T] * (16 * 32)
    # Pole: black line at col 2, rows 0-31
    for row in range(32):
        data[row * 16 + 2] = K
        data[row * 16 + 3] = K
    # Flag cloth: green rectangle rows 1-12, cols 4-14
    for row in range(1, 13):
        for col in range(4, 15):
            data[row * 16 + col] = G
    # Flag ball on top: yellow
    data[0 * 16 + 2] = Y
    data[0 * 16 + 3] = Y
    # Base: wider black
    for col in range(0, 6):
        data[31 * 16 + col] = K
    return format_array(name, data, comment)

def main():
    output_path = os.path.join(
        os.path.dirname(os.path.abspath(__file__)),
        "..", "HARDWARE", "GAME", "assets.c"
    )
    output_path = os.path.normpath(output_path)

    sections = []

    # Header
    sections.append(
        "/**\n"
        " * @file    assets.c\n"
        " * @brief   Game sprite/asset pixel data (RGB565 format)\n"
        " *\n"
        " * This file contains PLACEHOLDER sprite data for development and testing.\n"
        " * Replace with actual sprite data generated by sprite_converter.py:\n"
        " *   python tools/sprite_converter.py --input graphics/mario_bros.png \\\n"
        " *       --crop x,y,16,16 --output HARDWARE/GAME/assets.c --name spr_mario_stand_r\n"
        " *\n"
        " * Color key:\n"
        " *   0xF81F (magenta) = SPRITE_TRANSPARENT (skipped during rendering)\n"
        " *   0xF800 (red)     = Mario body\n"
        " *   0xBC40 (brown)   = Ground/platform\n"
        " *   0x87FF (lt blue) = Sky\n"
        " *   0xFFE0 (yellow)  = Coin\n"
        " *   0x07E0 (green)   = Flag\n"
        " *   0x0000 (black)   = Eyes / details\n"
        " */\n\n"
        '#include "assets.h"\n'
    )

    # Mario right-facing sprites
    sections.append("\n/* ============================================================\n"
                     " * Character sprites (facing right)\n"
                     " * ============================================================ */\n")
    sections.append(format_array("spr_mario_stand_r", flat(MARIO_STAND), "Mario standing (facing right)"))
    sections.append(format_array("spr_mario_walk_r1", flat(MARIO_WALK1), "Mario walk frame 1 (facing right)"))
    sections.append(format_array("spr_mario_walk_r2", flat(MARIO_WALK2), "Mario walk frame 2 (facing right)"))
    sections.append(format_array("spr_mario_jump_r", flat(MARIO_JUMP), "Mario jumping (facing right)"))

    # Mario left-facing sprites (horizontally flipped)
    def flip_h(grid):
        return [list(reversed(row)) for row in grid]

    sections.append("\n/* ============================================================\n"
                     " * Character sprites (facing left - horizontally flipped)\n"
                     " * ============================================================ */\n")
    sections.append(format_array("spr_mario_stand_l", flat(flip_h(MARIO_STAND)), "Mario standing (facing left)"))
    sections.append(format_array("spr_mario_walk_l1", flat(flip_h(MARIO_WALK1)), "Mario walk frame 1 (facing left)"))
    sections.append(format_array("spr_mario_walk_l2", flat(flip_h(MARIO_WALK2)), "Mario walk frame 2 (facing left)"))
    sections.append(format_array("spr_mario_jump_l", flat(flip_h(MARIO_JUMP)), "Mario jumping (facing left)"))

    # Tile sprites
    sections.append("\n/* ============================================================\n"
                     " * Tile sprites\n"
                     " * ============================================================ */\n")
    sections.append(generate_solid_tile(B, "spr_ground", "Ground/platform tile (brown)"))
    sections.append(generate_solid_tile(S, "spr_sky", "Sky tile (light blue)"))

    # Coin sprites
    sections.append("\n/* ============================================================\n"
                     " * Coin sprites (3-frame animation)\n"
                     " * ============================================================ */\n")
    sections.append(generate_coin(0, "spr_coin_1", "Coin animation frame 1 (full)"))
    sections.append(generate_coin(1, "spr_coin_2", "Coin animation frame 2 (medium)"))
    sections.append(generate_coin(2, "spr_coin_3", "Coin animation frame 3 (narrow)"))

    # Flag sprite
    sections.append("\n/* ============================================================\n"
                     " * Goal flag sprite (16x32)\n"
                     " * ============================================================ */\n")
    sections.append(generate_flag("spr_flag", "Goal flag sprite (16x32)"))

    content = "\n\n".join(sections) + "\n"

    os.makedirs(os.path.dirname(output_path), exist_ok=True)
    with open(output_path, "w", encoding="utf-8") as f:
        f.write(content)

    print(f"Generated: {output_path}")

    # Count arrays
    array_count = content.count("const u16 ")
    print(f"Total arrays: {array_count}")

    # Verify array sizes
    import re
    for match in re.finditer(r"const u16 (\w+)\[(\d+)\]", content):
        name = match.group(1)
        size = int(match.group(2))
        expected = 32 * 16 if "flag" in name else 16 * 16
        status = "OK" if size == expected else f"MISMATCH (expected {expected})"
        print(f"  {name}[{size}] - {status}")


if __name__ == "__main__":
    main()
