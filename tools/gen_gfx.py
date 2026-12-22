#!/usr/bin/env python3
"""Build the icon, banner, banner chime and FBI QR codes for WinDS 95.

Run: python3 tools/gen_gfx.py
Needs: pillow, qrcode
"""
import math
import os
import struct
import wave

from PIL import Image, ImageDraw, ImageFont
import qrcode

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
RELEASE_URL = "https://github.com/wgsgmilo-bit/WinDS-3DS/releases/latest/download"

TEAL = (0, 128, 128)
TEAL_D = (0, 100, 108)
FACE = (192, 192, 192)
NAVY = (0, 0, 128)
BLUE = (16, 132, 208)
WHITE = (255, 255, 255)
BLACK = (0, 0, 0)


def font(size):
    try:
        return ImageFont.load_default(size=size)
    except TypeError:
        return ImageFont.load_default()


def draw_flag(d, x, y, s):
    """Four-pane waving flag, size s (each pane is s x s)."""
    d.rectangle([x, y + 1, x + s - 1, y + s], fill=(220, 50, 50))
    d.rectangle([x + s + 1, y, x + 2 * s, y + s - 1], fill=(60, 170, 60))
    d.rectangle([x, y + s + 2, x + s - 1, y + 2 * s + 1], fill=(50, 110, 220))
    d.rectangle([x + s + 1, y + s + 1, x + 2 * s, y + 2 * s], fill=(250, 200, 50))


def draw_icon(path):
    s = 4
    im = Image.new("RGBA", (48 * s, 48 * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    # teal desktop tile
    d.rounded_rectangle([0, 0, 48 * s - 1, 48 * s - 1], radius=8 * s, fill=(0, 96, 104, 255))
    d.rounded_rectangle([s, s, 47 * s, 47 * s], radius=7 * s, fill=(0, 128, 132, 255))
    # retro window
    d.rectangle([6 * s, 8 * s, 42 * s, 40 * s], fill=BLACK + (255,))
    d.rectangle([7 * s, 9 * s, 41 * s, 39 * s], fill=FACE + (255,))
    d.rectangle([8 * s, 10 * s, 40 * s, 16 * s], fill=NAVY + (255,))
    d.rectangle([24 * s, 10 * s, 40 * s, 16 * s], fill=BLUE + (255,))
    # title buttons
    d.rectangle([35 * s, 11 * s, 39 * s, 15 * s], fill=FACE + (255,))
    d.rectangle([36 * s, 12 * s, 38 * s, 14 * s], fill=NAVY + (255,))
    # flag on the client area
    draw_flag(d, 12 * s, 21 * s, 5 * s)
    # desktop lines
    d.rectangle([28 * s, 22 * s, 39 * s, 23 * s], fill=(60, 60, 60, 255))
    d.rectangle([28 * s, 26 * s, 39 * s, 27 * s], fill=(60, 60, 60, 255))
    d.rectangle([28 * s, 30 * s, 36 * s, 31 * s], fill=(60, 60, 60, 255))
    # taskbar
    d.rectangle([8 * s, 35 * s, 40 * s, 38 * s], fill=(176, 176, 176, 255))
    d.rectangle([9 * s, 36 * s, 17 * s, 37 * s], fill=NAVY + (255,))
    im.resize((48, 48), Image.LANCZOS).save(path)


def draw_banner(path):
    im = Image.new("RGB", (256, 128), TEAL)
    d = ImageDraw.Draw(im)
    # subtle diagonal texture
    for i in range(0, 256, 8):
        d.line([(i, 0), (i + 40, 128)], fill=(0, 120, 122))
    # window frame
    d.rectangle([10, 14, 245, 113], fill=BLACK)
    d.rectangle([11, 15, 244, 112], fill=FACE)
    d.rectangle([12, 16, 243, 24], fill=NAVY)
    d.rectangle([128, 16, 243, 24], fill=BLUE)
    d.rectangle([232, 17, 242, 23], fill=FACE)
    draw_flag(d, 16, 17, 3)
    d.text((28, 17), "WinDS 95", font=font(10), fill=WHITE)
    # left art: flag and desktop icons
    draw_flag(d, 24, 36, 12)
    d.text((24, 70), "Retro desktop", font=font(10), fill=NAVY)
    d.text((24, 83), "for Nintendo 3DS", font=font(10), fill=(40, 40, 40))
    # right text
    d.text((104, 38), "WinDS 95", font=font(26), fill=NAVY)
    d.text((106, 70), "Start menu, taskbar, windows,", font=font(10), fill=(30, 30, 30))
    d.text((106, 83), "file manager, settings.", font=font(10), fill=(30, 30, 30))
    # mini taskbar
    d.rectangle([12, 103, 243, 111], fill=(176, 176, 176))
    d.rectangle([12, 103, 243, 104], fill=WHITE)
    d.rectangle([14, 105, 38, 110], fill=FACE)
    d.rectangle([16, 106, 22, 109], fill=NAVY)
    d.rectangle([228, 105, 241, 110], fill=(222, 222, 222))
    im.save(path)


def write_wav(path):
    rate = 44100
    frames = []

    def tone(freq, dur, vol=0.30):
        n = int(rate * dur)
        for i in range(n):
            t = i / rate
            env = math.exp(-3.5 * t / dur)
            frames.append(int(32767 * vol * env * math.sin(2 * math.pi * freq * t)))

    def silence(dur):
        frames.extend([0] * int(rate * dur))

    for freq in (523.25, 659.25, 783.99, 1046.5):
        tone(freq, 0.20)
        silence(0.03)
    silence(0.12)

    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(b"".join(struct.pack("<h", max(-32768, min(32767, f))) for f in frames))


def write_qr(path, url):
    qr = qrcode.QRCode(box_size=8, border=4, error_correction=qrcode.constants.ERROR_CORRECT_M)
    qr.add_data(url)
    qr.make(fit=True)
    img = qr.make_image(fill_color="#000080", back_color="white")
    img.save(path)


def main():
    gfx = os.path.join(REPO, "gfx")
    docs = os.path.join(REPO, "docs")
    os.makedirs(gfx, exist_ok=True)
    os.makedirs(docs, exist_ok=True)

    draw_icon(os.path.join(gfx, "icon48.png"))
    draw_banner(os.path.join(gfx, "banner256.png"))
    write_wav(os.path.join(gfx, "banner.wav"))
    write_qr(os.path.join(docs, "qr-cia.png"), RELEASE_URL + "/WinDS.cia")
    write_qr(os.path.join(docs, "qr-3dsx.png"), RELEASE_URL + "/WinDS.3dsx")
    print("gfx written: icon48.png, banner256.png, banner.wav, docs/qr-cia.png, docs/qr-3dsx.png")


if __name__ == "__main__":
    main()
