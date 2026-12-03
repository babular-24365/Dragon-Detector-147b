#!/usr/bin/env python3
"""Turn a picture into a Badge Mode file (.ddb) for the Waveshare ESP32-S3-LCD-1.47B.

The firmware draws a 240 x 240 picture and the 1.47B shows its middle 172 columns, so the art is
scaled to fit inside a 172 x 172 square in the middle (transparent areas become black).
Also writes a preview PNG of what the 172 x 320 glass will show.

Usage:   python make_badge_147b.py picture.png [out.ddb]
Needs Pillow (pip install pillow).
"""
import struct
import sys
from pathlib import Path

from PIL import Image, ImageOps

CANVAS = 240      # UI size the firmware draws (SCREEN_RES)
VISIBLE = 172     # columns the glass shows (LCD_147B_PANEL_W)
TOP = 40          # rows above the picture on the 320 tall glass (LCD_147B_TOP)


def build(path):
    with Image.open(path) as im:
        im = ImageOps.exif_transpose(im).convert("RGBA")
        im.thumbnail((VISIBLE, VISIBLE), Image.Resampling.LANCZOS)
        art = Image.new("RGBA", (CANVAS, CANVAS), (0, 0, 0, 255))
        art.alpha_composite(im, ((CANVAS - im.width) // 2, (CANVAS - im.height) // 2))
    rgb = art.convert("RGB")
    data = bytearray(b"DDB1" + struct.pack("<HH", CANVAS, CANVAS))
    raw = rgb.tobytes()
    for i in range(0, len(raw), 3):
        r, g, b = raw[i], raw[i + 1], raw[i + 2]
        data += struct.pack(">H", ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3))
    left = (CANVAS - VISIBLE) // 2
    glass = Image.new("RGB", (VISIBLE, 320), (0, 0, 0))
    glass.paste(rgb.crop((left, 0, left + VISIBLE, CANVAS)), (0, TOP))
    return bytes(data), glass


def main(argv):
    if len(argv) not in (2, 3):
        print(__doc__)
        return 2
    src = Path(argv[1])
    out = Path(argv[2]) if len(argv) == 3 else src.with_suffix(".ddb")
    data, glass = build(src)
    assert len(data) == 8 + CANVAS * CANVAS * 2
    out.write_bytes(data)
    preview = out.with_name(out.stem + "-preview.png")
    glass.save(preview)
    print("Wrote %s (%d bytes) and %s" % (out, len(data), preview))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
