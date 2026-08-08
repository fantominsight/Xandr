#!/usr/bin/env python3
"""Generates x18/x18_font.h from the Foxiwium kernel font table (font.h).

Keeps the Xandr engine self-contained: the glyphs are byte-identical to the
kernel's 8x16 VGA font, but the drawing code is rewritten on top of X18_Raster.
"""
import re
import sys
import os

SRC = "/media/licheng/E/E/foxiwium/kernel/graphics/font.h"
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "x18", "x18_font.h")

with open(SRC, "r", encoding="utf-8") as f:
    text = f.read()

# Collect all glyph row arrays: lines containing '{0x..,...,0x..}' with 16 entries.
rows = re.findall(r"\{([0-9a-fA-FxX,\s]+)\}", text)
glyphs = []
for r in rows:
    nums = [int(v, 16) for v in r.split(",") if v.strip()]
    if len(nums) == 16 and all(0 <= n <= 255 for n in nums):
        glyphs.append(nums)

if len(glyphs) != 96:
    sys.exit(f"expected 96 glyphs, got {len(glyphs)}")

header = """#pragma once
#include "x18_raster.h"

// ============================================================================
// X18 font — 8x16 VGA bitmap (CP437, chars 32..127).
// Сгенерировано автоматически из kernel/graphics/font.h: глифы идентичны
// шрифту ядра Foxiwium, поэтому тексты совпадают пиксель в пиксель.
// ============================================================================

namespace x18 {

constexpr int FONT_W = 8;
constexpr int FONT_H = 16;

static constexpr uint8_t font_data[96][16] = {
"""

lines = []
for g in glyphs:
    vals = ",".join(f"0x{v:02x}" for v in g)
    lines.append("    {" + vals + "},")
header += "\n".join(lines)

header += """
};

// Нарисовать символ; origin = левый верхний угол глифа.
inline void draw_char(Raster& r, int x, int y, char c, Color color, int scale = 1) {
    uint8_t idx = (uint8_t)c;
    if (idx < 32 || idx > 127) idx = 32;
    const uint8_t* g = font_data[idx - 32];
    if (scale < 1) scale = 1;
    for (int row = 0; row < FONT_H; row++) {
        uint8_t bits = g[row];
        for (int col = 0; col < FONT_W; col++) {
            if (bits & (0x80 >> col)) {
                if (scale == 1) {
                    r.put(x + col, y + row, color);
                } else {
                    r.fill(x + col * scale, y + row * scale, scale, scale, color);
                }
            }
        }
    }
}

inline int text_width(const char* str, int scale = 1) {
    int n = 0;
    while (*str) { n++; str++; }
    return n * FONT_W * scale;
}

// Нарисовать строку с поддержкой '\\n'.
inline void draw_text(Raster& r, int x, int y, const char* str,
                      Color color, int scale = 1) {
    int ox = x;
    while (*str) {
        if (*str == '\\n') {
            x = ox;
            y += FONT_H * scale + 2;
        } else {
            draw_char(r, x, y, *str, color, scale);
            x += FONT_W * scale;
        }
        str++;
    }
}

inline void draw_text_centered(Raster& r, int cx, int y, const char* str,
                               Color color, int scale = 1) {
    draw_text(r, cx - text_width(str, scale) / 2, y, str, color, scale);
}

} // namespace x18
"""

with open(OUT, "w", encoding="utf-8") as f:
    f.write(header)

print(f"generated {OUT} with {len(glyphs)} glyphs")
