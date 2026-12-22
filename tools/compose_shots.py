#!/usr/bin/env python3
"""Compose the PPM frames from `make preview` into PNG screenshots.

Run: python3 tools/compose_shots.py build/shots docs/screenshots
Each image shows the top screen (400x240) and the touch screen (320x240)
side by side, with the 3DS screen rotation undone (PPM frames are upright).
"""
import glob
import os
import sys

from PIL import Image


def load_ppm(path):
    with open(path, "rb") as f:
        data = f.read()
    # header: P6\n<w> <h>\n255\n
    parts = data.split(b"\n", 3)
    if parts[0] != b"P6":
        raise ValueError("not a P6 PPM: " + path)
    w, h = map(int, parts[1].split())
    px = parts[3]
    return Image.frombytes("RGB", (w, h), px[: w * h * 3])


def main():
    shot_dir = sys.argv[1] if len(sys.argv) > 1 else "build/shots"
    out_dir = sys.argv[2] if len(sys.argv) > 2 else "docs/screenshots"
    os.makedirs(out_dir, exist_ok=True)
    names = sorted(os.path.basename(p)[:-8] for p in glob.glob(os.path.join(shot_dir, "*-top.ppm")))
    for name in names:
        top = load_ppm(os.path.join(shot_dir, name + "-top.ppm"))
        bot = load_ppm(os.path.join(shot_dir, name + "-bottom.ppm"))
        gap = 12
        canvas = Image.new("RGB", (top.width + gap + bot.width, max(top.height, bot.height)), (24, 24, 28))
        canvas.paste(top, (0, 0))
        canvas.paste(bot, (top.width + gap, 0))
        canvas.save(os.path.join(out_dir, name + ".png"))
    print("wrote %d screenshots to %s" % (len(names), out_dir))


if __name__ == "__main__":
    main()
