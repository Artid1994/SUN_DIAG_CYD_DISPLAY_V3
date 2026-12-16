#!/usr/bin/env python3
"""Verify src/assets_v3/bg_pageN.c against the original UI screenshots."""

import os
import re
import sys

from PIL import Image

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT_DIR = os.path.join(PROJECT, "src", "assets_v3")
SRC_DIR = os.path.join(os.path.dirname(PROJECT), "ภาพ ui")
NAMES = {
    1: "หน้า 1 สไตล์ Zontes 703T.png",
    2: "หน้า 2: Live Data 18 Sensors.png",
    3: "หน้า 3: DTC Diagnostic.png",
    4: "หน้า 4: Settings.png",
    5: "หน้า 5: Pro GPS Drag.png",
}

ok = True
for n in range(1, 6):
    path = os.path.join(OUT_DIR, "bg_page%d.c" % n)
    txt = open(path, encoding="utf-8").read()
    body = txt.split("bg_page%d_map[] = {" % n, 1)[1].split("};")[0]
    vals = [int(x, 16) for x in re.findall(r"0x[0-9A-Fa-f]{2}", body)]
    im = Image.open(os.path.join(SRC_DIR, NAMES[n])).convert("RGB").resize((320, 240), Image.LANCZOS)
    px = im.load()
    exp = bytearray()
    for y in range(240):
        for x in range(320):
            r, g, b = px[x, y]
            v = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
            exp += v.to_bytes(2, "little")
    same = bytes(vals) == bytes(exp)
    ok &= same and len(vals) == 153600
    print("page %d: bytes=%d match_source=%s" % (n, len(vals), same))

sys.exit(0 if ok else 1)