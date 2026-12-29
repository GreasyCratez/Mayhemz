"""panel_paint.py - the silk-screen print on Mayhemz's panel, one picture per page, drawn from code.

    python tools/panel_paint.py          writes tools/chassis/print_<page>.png and keys_<page>.png (3 x screen pixels)

White print on slate metal: the Greasy.wtf mark and the wordmark in the header, a boxed caption over every Q-Link column
(the slopes of the metal keep the columns apart), a ring of scale marks round every knob, the names. Original lettering; no maker's marks but our own.
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_mark  # noqa: E402
import panel  # noqa: E402
import panel_geom as G  # noqa: E402

S = 3
PANEL, INK, HEAD, SOFT = G.PANEL, (232, 235, 238), (242, 244, 246), (190, 198, 206)
RULE, TICK, TAB, TABINK, ACCENT = (128, 138, 148), (214, 218, 222), (22, 24, 28), (232, 235, 238), (255, 66, 60)
KEY = G.KEY


OUT = os.path.join(HERE, "chassis")


def font(size, kind="semi"):
    name = {"semi": "BarlowSemiCondensed-SemiBold.ttf", "medium": "BarlowSemiCondensed-Medium.ttf",
            "black": "TitilliumWeb-Black.ttf", "bold": "TitilliumWeb-Bold.ttf"}[kind]
    return ImageFont.truetype(os.path.join(HERE, "fonts", name), int(round(size * S)))


def text(d, x, y, s, size, fill=None, anchor="lm", track=0.0, kind="semi"):
    """Text at screen pixel x, y. Returns its width in screen pixels."""
    fill = fill or INK
    f = font(size, kind)
    if not track:
        d.text((x * S, y * S), s, font=f, fill=fill, anchor=anchor)
        return f.getlength(s) / S
    w = sum(f.getlength(c) for c in s) / S + track * (len(s) - 1)
    cx = x - w / 2.0 if anchor[0] == "m" else x - w if anchor[0] == "r" else x
    for c in s:
        d.text((cx * S, y * S), c, font=f, fill=fill, anchor="l" + anchor[1])
        cx += f.getlength(c) / S + track
    return w


def frame(d, box, title):
    """A column's caption in a small black box, like the boxed words on old samplers."""
    x0, y0 = box[0] + 8, box[1] + 7
    f = font(18)
    w = sum(f.getlength(c) for c in title) / S + 1.8 * (len(title) - 1)
    d.rounded_rectangle([x0 * S, y0 * S, (x0 + w + 20) * S, (y0 + 22) * S], radius=3 * S, fill=TAB)
    text(d, x0 + 10, y0 + 10.5, title, 18, TABINK, "lm", 1.8)


def scale(d, x, y, bipolar, steps=0):
    """Scale marks round a knob: eleven (the ends and the middle longer), or one per choice of a short list."""
    r = G.KNOB[0] * G.PPU
    n = steps if 2 <= steps <= 9 else 11
    for i in range(n):
        a = math.radians(-G.SWEEP / 2 + G.SWEEP * i / (n - 1))
        major = i in (0, n - 1) or (n % 2 == 1 and i == n // 2) or steps
        r0, r1 = r + 5, r + (12 if major else 9.5)
        p = [(x + q * math.sin(a), y - q * math.cos(a)) for q in (r0, r1)]
        col = ACCENT if bipolar and n % 2 == 1 and i == n // 2 else TICK if major else RULE
        d.line([(p[0][0] * S, p[0][1] * S), (p[1][0] * S, p[1][1] * S)], fill=col, width=int((2.2 if major else 1.5) * S))


def wordmark(d, x, y, name="MAYHEMZ", size=31):
    """MAYHEMZ: heavy, wide-set letters. Returns the right edge."""
    return x + text(d, x, y, name, size, HEAD, "lm", 5.4 * size / 31, "black")


def header(im, d, page):
    gc_mark.stamp(im, 60 * S, int((G.HEADER_Y + 1 - 80 / gc_mark.ASPECT / 2) * S), 80 * S, HEAD)
    x = wordmark(d, 162, G.HEADER_Y - 1) + 22
    d.line([x * S, (G.HEADER_Y - 14) * S, x * S, (G.HEADER_Y + 14) * S], fill=RULE, width=int(1.4 * S))
    text(d, x + 20, G.HEADER_Y, G.SUBTITLE[page], 22, SOFT, "lm", 0.4, "medium")
    w = text(d, G.W - 74, G.HEADER_Y, page, 22, HEAD, "rm", 3.2)
    d.rounded_rectangle([(G.W - 74 - w - 30) * S, (G.HEADER_Y - 5) * S, (G.W - 74 - w - 14) * S, (G.HEADER_Y + 5) * S], radius=5 * S, fill=ACCENT)


def guide(d):
    x0 = G.GUIDE_FRAME[0]
    for k, line in enumerate(G.GUIDE):
        text(d, x0 + 8, 112 + 44 * k, line, 24, INK, "lm", 0.2, "medium")


def lamps(im):
    """The pad's glass: 8 x 8 red blocks that are off, each a little brighter in its middle."""
    x0, y0, x1, y1 = [v * S for v in G.PAD]
    w, h = G.DOT[0] * S, G.DOT[1] * S
    yy, xx = np.mgrid[0:h, 0:w]
    u, v = np.abs(xx + 0.5 - w / 2) / (w / 2 - 2 * S), np.abs(yy + 0.5 - h / 2) / (h / 2 - 2 * S)
    glow = np.clip(1 - np.hypot(u, v) * 0.75, 0, 1)[..., None]
    tile = np.where((np.maximum(u, v) < 1)[..., None], np.array((30, 7, 10)) + glow * np.array((34, 6, 8)), np.array((9, 4, 6)))
    im.paste(Image.fromarray(np.tile(tile, (panel.GRID, panel.GRID, 1)).astype(np.uint8)), (x0, y0))


def paint(page):
    im = Image.new("RGB", (G.W * S, G.H * S), PANEL)
    d = ImageDraw.Draw(im)
    if page == "PAD":
        gc_mark.stamp(im, 40 * S, int((47 - 104 / gc_mark.ASPECT / 2) * S), 104 * S, HEAD)
        wordmark(d, 438, 50, size=26)
        d.rounded_rectangle([684 * S, 42 * S, 700 * S, 52 * S], radius=5 * S, fill=ACCENT)
    else:
        header(im, d, page)
    for k, (caption, box, col) in enumerate(G.columns(page)):
        if not G.on_box(page, k):
            frame(d, box, caption)
    if page in G.WINDOW:
        frame(d, *G.WINDOW[page])
    if page == "MOTION":
        guide(d)
    for i, cell in G.cells(page):
        p, par = G.parts(cell), G.PARAMS[i]
        scale(d, p["knob"][0], p["knob"][1], par[3] < 0 or par[0] in "xy", len(par[7]) if par[6] == "choice" else 0)
        text(d, p["name"][0], p["name"][1], G.short(i), 22, INK, "mm" if cell[2] - cell[0] < 140 else "lm", 1.2)
    if page == "PAD":
        text(d, 692, 194, "MOTION", 22, INK, "mm", 1.6)
        text(d, 92, 226, "TAIL", 22, INK, "mm", 1.6)
        fx, top, bot = G.FADER
        for k in range(11):
            y = bot - 14 - (bot - top - 28) * k / 10
            for side in (-1, 1):
                d.line([(fx + side * 12) * S, y * S, (fx + side * (24 if k % 5 == 0 else 19)) * S, y * S], fill=TICK if k % 5 == 0 else RULE, width=int((2.2 if k % 5 == 0 else 1.5) * S))
    im.save(os.path.join(OUT, "print_%s.png" % page.lower()))
    caps = Image.new("RGB", im.size, G.RUBBER); d = ImageDraw.Draw(caps)                  # the key caps' own print, projected onto them by the bake
    if page == "PAD":
        lamps(caps)
    for (x0, y0, x1, y1), label, colour, *_ in G.keys(page).values():
        line = tuple(int(c * 0.80) for c in KEY[colour])
        d.rounded_rectangle([(x0 + 4) * S, (y0 + 4) * S, (x1 - 4) * S, (y1 - 4) * S], radius=5 * S, outline=line, width=int(2.2 * S))
        rows = label.split() if x1 - x0 < 130 else [label]
        size = 30 if len(label) == 1 or x1 - x0 > 130 else 23
        while max(font(size).getlength(r) / S for r in rows) > x1 - x0 - 20:
            size -= 1
        for k, r in enumerate(rows):
            text(d, (x0 + x1) / 2, (y0 + y1) / 2 + (k - (len(rows) - 1) / 2) * 27, r, size, INK, "mm", 0.4 if size < 30 else 2.4)
    caps.save(os.path.join(OUT, "keys_%s.png" % page.lower()))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    for page in G.PAGES:
        paint(page)
    print("print: %d pages" % len(G.PAGES))
