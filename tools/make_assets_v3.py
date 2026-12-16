#!/usr/bin/env python3
"""Generate LVGL v8 image assets (bg_page1..5) from the UI screenshots.

Source : <project>/ภาพ ui/*.png  (1448x1086)
Output : SUN_DIAG_CYD_DISPLAY_V3/src/assets_v3/bg_pageN.c + bg_v3_assets.h

Every image is resized to exactly 320x240 RGB and converted to
LV_IMG_CF_TRUE_COLOR / LV_COLOR_DEPTH 16, byte order matching
LV_COLOR_16_SWAP in lv_conf.h (0 = little-endian, no swap).
"""

import glob
import os
import re
import sys

from PIL import Image

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC_DIR = os.path.join(os.path.dirname(PROJECT), "ภาพ ui")
OUT_DIR = os.path.join(PROJECT, "src", "assets_v3")

WIDTH, HEIGHT = 320, 240
SWAP = 0  # must match LV_COLOR_16_SWAP in src/lv_conf.h


def rgb565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def page_no(name):
    m = re.search(r"หน้า\s*(\d+)", name)
    return int(m.group(1)) if m else None


def main():
    pairs = []
    for path in sorted(glob.glob(os.path.join(SRC_DIR, "*.png"))):
        n = page_no(os.path.basename(path))
        if n is not None:
            pairs.append((n, path))
    pairs.sort()
    if [n for n, _ in pairs] != [1, 2, 3, 4, 5]:
        sys.exit("expected pages 1-5, got %s" % [n for n, _ in pairs])

    os.makedirs(OUT_DIR, exist_ok=True)

    header = [
        "/*",
        ' * SUN DIAG GAUGE - CYD 2.8" ILI9341 (320x240)',
        " * LVGL v8.3 background assets, pages 1-5.",
        " * Colors: LV_IMG_CF_TRUE_COLOR, LV_COLOR_DEPTH 16, LV_COLOR_16_SWAP %d" % SWAP,
        ' * Generated from the 5 page screenshots in "ภาพ ui/" (1448x1086 -> 320x240).',
        " */",
        "#ifndef BG_V3_ASSETS_H",
        "#define BG_V3_ASSETS_H",
        "",
        "#include <lvgl.h>",
        "",
    ]
    for i in range(1, 6):
        header.append("LV_IMG_DECLARE(bg_page%d);" % i)
    header += ["", "#endif /* BG_V3_ASSETS_H */", ""]
    with open(os.path.join(OUT_DIR, "bg_v3_assets.h"), "w", encoding="utf-8") as f:
        f.write("\n".join(header))
    print("header: bg_v3_assets.h")

    for n, path in pairs:
        src_name = os.path.basename(path)
        with Image.open(path) as pim:
            ow, oh = pim.size
        im = Image.open(path).convert("RGB").resize((WIDTH, HEIGHT), Image.LANCZOS)
        px = im.load()
        data = bytearray()
        for y in range(HEIGHT):
            for x in range(WIDTH):
                v = rgb565(px[x, y][0], px[x, y][1], px[x, y][2])
                if SWAP:
                    v = ((v & 0xFF) << 8) | ((v >> 8) & 0xFF)
                data += v.to_bytes(2, "little")
        if len(data) != WIDTH * HEIGHT * 2:
            sys.exit("bad data size for page %d" % n)

        lines = []
        for i in range(0, len(data), 12):
            lines.append("    " + ", ".join("0x%02X" % b for b in data[i:i + 12]) + ",")

        body = [
            "/*",
            " * SUN DIAG GAUGE - CYD V3 background page %d" % n,
            " * Source : %s (%dx%d -> %dx%d)" % (src_name, ow, oh, WIDTH, HEIGHT),
            " * Format : LV_IMG_CF_TRUE_COLOR, 16 bpp, LV_COLOR_16_SWAP %d" % SWAP,
            " * Size   : %d bytes (%dx%d px)" % (len(data), WIDTH, HEIGHT),
            " */",
            '#include "bg_v3_assets.h"',
            "",
            "static const uint8_t bg_page%d_map[] = {" % n,
        ]
        body += lines
        body += [
            "};",
            "",
            "const lv_img_dsc_t bg_page%d = {" % n,
            "  .header.always_zero = 0,",
            "  .header.w = %d," % WIDTH,
            "  .header.h = %d," % HEIGHT,
            "  .data_size = %d," % len(data),
            "  .header.cf = LV_IMG_CF_TRUE_COLOR,",
            "  .data = bg_page%d_map," % n,
            "};",
            "",
        ]
        out_path = os.path.join(OUT_DIR, "bg_page%d.c" % n)
        with open(out_path, "w", encoding="utf-8") as f:
            f.write("\n".join(body))
        print("page %d: %-45s -> %-16s %d bytes"
              % (n, src_name, os.path.basename(out_path), os.path.getsize(out_path)))


if __name__ == "__main__":
    main()