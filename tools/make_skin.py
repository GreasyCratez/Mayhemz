"""The skin of Mayhemz: the live parts on top of the rendered instrument.

    python tools/make_skin.py build/params.json skins --preview docs/skin-preview

The pages are 3D plates baked once with Blender (tools/panel_paint.py, then tools/render_all.py -> tools/chassis/,
checked in). This script needs only Pillow + NumPy and writes skins/ (TUI.json, Q-Links.json, PNGs):

  knobs      the plate holds the knob; a film strip holds its black pointer (one strip per slope)
  read-outs  the plate holds the dark glass; the live value is a Label on it; the big display is a strip of light-bar words
  the pad    a clear XYPad (ResetOnGestureEnd: X and Y go back to 0 when the finger lifts) over three display-only
             XYPads: the light under the finger and the two places it was before. They move in steps of one light, so the
             picture always lies exactly on the 8 x 8 lights of the plate. A copy of the plate round the glass lies over
             them, so no light spills onto the panel
  keys       the cap is in the plate; when it is on, a lit picture of the same cap lies over it
  EFFECTS    three sets of 32 keys, one set per effect slot, shown by the parameter "Pick For"

Every page is in vertical Q-Link columns (top knob = top control).
"""
import argparse, json, os, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont
here = Path(__file__).resolve().parent
sdk = Path(os.getenv("MPC_SDK", here.parents[2])); sys.path.insert(0, str(sdk / "tools"))
from gen_ui import Obj, obj, entry, component_definition as comp, action, knob_filmstrip_data, overlay_component, knob_overlay_data, dump_json
import panel, panel_geom as G
import gc_mark  # noqa: F401  the Greasy.wtf mark is printed by panel_paint.py
from knob_indent_line import indent_line_strip

ap = argparse.ArgumentParser(); ap.add_argument("params", type=Path); ap.add_argument("out", type=Path); ap.add_argument("--preview", type=Path, required=True)
args = ap.parse_args()
for path in (args.out, args.preview): path.mkdir(parents=True, exist_ok=True)
P = json.loads(args.params.read_text())["params"]; Q = panel.params; ID = panel.ID; TABS = panel.TABS
assert len(P) == len(Q) and all(p["name"] == q[1] for p, q in zip(P, Q)), "panel.py and the build disagree"
CHASSIS = here / "chassis"; PTR = {n: json.loads((CHASSIS / ("pointer_%s.json" % n.lower())).read_text()) for n in G.PAGES}
RED, FOCUS, KNOB_BOX, FRAMES, VALUE = (255, 98, 82), (255, 160, 70), 72, 101, 25


def handle(i): return "Parameter %d" % i
def rect(*v): return " ".join(str(int(round(x))) for x in v)
def argb(c): return "ff%02x%02x%02x" % tuple(c[:3])
def when(k, n, i): return ["IndexedEnabling/%d/%d/%s" % (k, n, handle(i))]
def font(size): return ImageFont.truetype(str(here / "fonts/TitilliumWeb-Bold.ttf"), size)


assets, defs, tabs, links, touch = {}, {"knob overlay": overlay_component("KnobOverlay", knob_overlay_data(False), "ff16181c")}, [], [], []
ACTS = [action("Mouse Down", "Q-Link", "Data", ""), action("Double Click", "Show Overlay", "Data", "knob overlay"), action("Enter Pressed", "Show Overlay", "Data", "knob overlay")]


def asset(name, make):
    if name not in assets: assets[name] = make()
    return name


def value_label(size): return obj(("version", 1), ("textStyle", obj(("version", 1), ("font", obj(("version", 1), ("name", "Titillium Web"), ("style", "SemiBold"), ("height", float(size)))), ("colour", argb(RED)), ("justification", "left verticallyCentred"), ("case", "Original"))), ("type", "Value"), ("handleName", "Data"))
def focus(w, h): return entry("focus", "Focus", obj(("version", 1), ("backgroundColour", "10ffffff"), ("outlineColour", argb(FOCUS)), ("backgroundInset", 1.), ("outlineThickness", 2.)), rect(0, 0, w, h), "No", "Show", "WhenFocussed")
def film(file, frames): return Obj([("version", 2), ("imageType", "FilmStrip"), ("colour", "0"), ("image", file), ("numFrames", frames), ("handleName", "Data")])
def still(name, file, x, y): kids.append(entry(name, "Image", obj(("version", 2), ("imageType", "Regular"), ("colour", "0"), ("image", file)), rect(x, y, *assets[file].size), "No", "Show", "Always")); fg.alpha_composite(assets[file], (int(x), int(y)))


def pointer(p):
    """The black line in the cap; the cap leans with the slope its knob stands on, so each slope has its own strip."""
    c = KNOB_BOX / 2.0
    return indent_line_strip(KNOB_BOX, FRAMES, (c + p["at"][0], c + p["at"][1]), p["ax"], p["ay"], sweep=G.SWEEP, rho=(0.10, 0.97), width=0.24, depth=1.0, paint=(12, 12, 14))


LEAN = {}


def cell(i, q):
    x0, y0, x1, y1 = q; w, h = x1 - x0, y1 - y0; p = G.parts(q); kx, ky = p["knob"]; win = p["window"]; size = 22 if w < 140 else VALUE
    p3 = PTR[TABS[len(tabs)][0]][str(i)]; tag = LEAN.setdefault(json.dumps(p3), len(LEAN)); file = asset("pointer%d.png" % tag, lambda: pointer(p3)); key = "cell %d %d%s" % (w, tag, "" if win else " bare")
    defs.setdefault(key, comp(ACTS, [focus(w, h), entry("knob", "Knob", knob_filmstrip_data(file, FRAMES), rect(kx - x0 - 36, ky - y0 - 36, KNOB_BOX, KNOB_BOX), "No", "Show", "Always")] +
                              ([entry("value", "Label", value_label(size), rect(win[0] - x0 + 8, win[1] - y0, win[2] - win[0] - 9, win[3] - win[1]), "No", "Show", "Always")] if win else []), "00000000"))
    kids.append(entry(P[i]["name"], key, obj(("version", 1), ("handleName", "Data")), rect(x0, y0, w, h), "Yes", "Hide", "Always", remap=[("Data", handle(i))]))
    touch.append((len(tabs), P[i]["name"], x0, y0, w, h))
    if win: ImageDraw.Draw(fg).text((win[0] + 8, (win[1] + win[3]) / 2), P[i]["display"], font=font(18), fill=RED, anchor="lm")
    f = int(round(P[i]["default"] * (FRAMES - 1))); fg.alpha_composite(assets[file].crop((0, f * KNOB_BOX, KNOB_BOX, (f + 1) * KNOB_BOX)), (int(kx - 36), int(ky - 36)))


FADER_FRAMES = 65


def fader_strip():
    """The cap of the long fader, cut out of the second PAD bake with its shadow, at every place along the slot."""
    fx, top, bot = G.FADER; cw, ch = G.FADER_CAP; w, h = 80, bot - top + 24; mid = (top + bot) // 2; box = (fx - 40, mid - 34, fx + 40, mid + 46)
    a, b = (np.asarray(im.convert("RGB").crop(box)).astype(np.float32) for im in (bg, Image.open(CHASSIS / "plate_cap.png")))
    yy, xx = np.mgrid[0:80, 0:80]; body = (xx - 39.5 >= -cw / 2) & (xx - 39.5 <= cw / 2 + 3) & (yy >= 34 - ch / 2) & (yy <= 34 + ch / 2 + 7)      # top face and front wall
    shade = np.clip(1 - (b.mean(-1) + 4) / (a.mean(-1) + 4) - 0.03, 0, 1); al = np.where(body, 1.0, shade); rgb = np.where(body[..., None], b, 0)
    al = np.where(body, al, al * np.clip((31 - np.abs(xx - 39.5)) / 4, 0, 1))      # the read-out beside the slot reflects the cap: not part of it
    cap = Image.fromarray(np.dstack([rgb, al * 255]).clip(0, 255).astype(np.uint8), "RGBA"); im = Image.new("RGBA", (w, h * FADER_FRAMES)); travel = bot - top - 28
    for f in range(FADER_FRAMES):
        one = Image.new("RGBA", (w, h)); one.paste(cap, (0, int(round(12 + bot - top - 14 - travel * f / (FADER_FRAMES - 1))) - 34)); im.paste(one, (0, h * f))
    return im


def fader(i, q):
    x0, y0, x1, y1 = q; w, h = x1 - x0, y1 - y0; fx, top, bot = G.FADER; a, b, c, e = G.FADER_GLASS; f = asset("fader.png", fader_strip); fh = bot - top + 24
    defs["fader"] = comp(ACTS, [focus(w, h), entry("knob", "Knob", knob_filmstrip_data(f, FADER_FRAMES), rect(fx - 40 - x0, top - 12 - y0, 80, fh), "No", "Show", "Always"),
                                entry("value", "Label", value_label(22), rect(a - x0 + 5, b - y0, c - a - 5, e - b), "No", "Show", "Always")], "00000000")
    kids.append(entry(P[i]["name"], "fader", obj(("version", 1), ("handleName", "Data")), rect(x0, y0, w, h), "Yes", "Hide", "Always", remap=[("Data", handle(i))])); touch.append((len(tabs), P[i]["name"], x0, y0, w, h))
    k = int(round(P[i]["default"] * (FADER_FRAMES - 1))); fg.alpha_composite(assets[f].crop((0, k * fh, 80, k * fh + fh)), (fx - 40, top - 12)); ImageDraw.Draw(fg).text((a + 5, (b + e) / 2), P[i]["display"], font=font(16), fill=RED, anchor="lm")


SEG = {c: v.split() for c, v in {   # which bars of a 14-bar character are on
    "A": "a b c e f g h", "B": "a b c d h i l", "C": "a d e f", "D": "a b c d i l", "E": "a d e f g h", "F": "a e f g h", "G": "a c d e f h", "H": "b c e f g h", "I": "a d i l",
    "J": "b c d e", "K": "e f g j m", "L": "d e f", "M": "b c e f k j", "N": "b c e f k m", "O": "a b c d e f", "P": "a b e f g h", "Q": "a b c d e f m", "R": "a b e f g h m",
    "S": "a c d f g h", "T": "a i l", "U": "b c d e f", "V": "e f n j", "W": "b c e f n m", "X": "k j n m", "Y": "k j l", "Z": "a d j n", " ": ""}.items()}
BAR = dict(a=((0, 0), (2, 0)), b=((2, 0), (2, 2)), c=((2, 2), (2, 4)), d=((0, 4), (2, 4)), e=((0, 2), (0, 4)), f=((0, 0), (0, 2)), g=((0, 2), (1, 2)), h=((1, 2), (2, 2)),
           i=((1, 0), (1, 2)), l=((1, 2), (1, 4)), k=((0, 0), (1, 2)), j=((2, 0), (1, 2)), n=((0, 4), (1, 2)), m=((2, 4), (1, 2)))


def led_words():
    """The 32 effect names in red light bars, one frame each, over the bars that are off."""
    x0, y0, x1, y1 = G.DISPLAY; w, h = x1 - x0, y1 - y0; s = 4; pitch, cw, ch = 18.2, 11.5, 25.0; im = Image.new("RGBA", (w, h * 32))
    for k, t in enumerate(panel.EFFECTS):
        cold, hot = Image.new("L", (w * s, h * s)), Image.new("L", (w * s, h * s)); dc, dh = ImageDraw.Draw(cold), ImageDraw.Draw(hot)
        for n in range(12):
            c = t.upper()[n] if n < len(t) else " "; ox, oy = 11 + n * pitch, (h - ch) / 2
            for bar, (p, q) in BAR.items():
                ends = []
                for a, b in ((p, q), (q, p)):          # pull both ends in, so the bars do not touch
                    dx, dy = (b[0] - a[0]) * cw / 2, (b[1] - a[1]) * ch / 4; r = 1.7 / max(1e-6, (dx * dx + dy * dy) ** 0.5); y = a[1] * ch / 4 + dy * r
                    ends.append(((ox + a[0] * cw / 2 + dx * r + (ch - y) * 0.10) * s, (oy + y) * s))
                dc.line(ends, fill=255, width=9)
                if bar in SEG[c]: dh.line(ends, fill=255, width=13)
        size = (w, h); glow = hot.filter(ImageFilter.GaussianBlur(3 * s)).resize(size, Image.LANCZOS); one = Image.new("RGBA", size, (255, 40, 30, 0))
        for mask, colour, power in ((cold, (120, 22, 20), 0.30), (glow, (255, 40, 30), 0.60), (hot, (255, 84, 66), 1.0)):
            m = mask if mask.size == size else mask.resize(size, Image.LANCZOS); lay = Image.new("RGBA", size, colour + (0,)); lay.putalpha(m.point(lambda v: int(v * power))); one.alpha_composite(lay)
        im.paste(one, (0, h * k))
    return im


def display():
    """PAD: the name of the effect whose key (A, B, C) was tapped last, in light bars."""
    x0, y0, x1, y1 = G.DISPLAY; w, h = x1 - x0, y1 - y0; f = asset("words.png", led_words)
    for s, slot in enumerate("abc"): kids.append(entry("display " + slot, "Image", film(f, 32), rect(x0, y0, w, h), "No", "Hide", "Always", remap=[("Data", handle(ID["fx" + slot]))], invalidating=when(s, 3, ID["slot"])))
    k = P[ID["fxa"]]["defaultPlain"]; fg.alpha_composite(assets[f].crop((0, h * k, w, h * k + h)), (x0, y0))


def lit(q, colour):
    """The same cap, lit from inside in the colour of its line."""
    x0, y0, x1, y1 = q; a = np.asarray(bg.crop((x0, y0, x1, y1)).convert("RGB")).astype(np.float32); h, w = a.shape[:2]
    lum = a.mean(-1, keepdims=True); text = np.clip((lum - 90) / 80, 0, 1); tone = np.array(colour, np.float32)
    yy, xx = np.mgrid[0:h, 0:w]; edge = np.minimum.reduce([xx, yy, w - 1 - xx, h - 1 - yy])[..., None]
    mid = 1 - np.hypot((xx - w / 2) / (w * 0.75), (yy - h / 2) / (h * 0.75))[..., None].clip(0, 1); base = tone * (0.72 + 0.28 * mid) + 46 * mid + a * 0.12
    text = text * (edge > 9); out = base * (1 - text) + np.array((14, 12, 14), np.float32) * text; out += np.clip(1 - np.abs(edge - 1) / 2.0, 0, 1) * 40
    im = Image.fromarray(np.clip(out, 0, 255).astype(np.uint8)).convert("RGBA"); m = Image.new("L", (w * 4, h * 4)); ImageDraw.Draw(m).rounded_rectangle((0, 0, w * 4 - 1, h * 4 - 1), 20, fill=255); im.putalpha(m.resize((w, h), Image.LANCZOS)); return im


def button(name, on, q, i, bid, group, cond=None):
    x0, y0, x1, y1 = q; w, h = x1 - x0, y1 - y0; off = asset("clear.png", lambda: Image.new("RGBA", (8, 8)))
    data = obj(("version", 2), ("onImage", on), ("offImage", off), ("buttonId", bid), ("numButtonsInGroup", group), ("handleName", "Data"), ("gestureBehaviour", "Instant"))
    d = "key %s" % name; defs[d] = comp([], [entry("button", "Button", data, rect(0, 0, w, h), "No", "Show", "Always")], "00000000")
    kw = dict(remap=[("Data", handle(i))]);
    if cond: kw["invalidating"] = cond
    kids.append(entry(name, d, obj(("version", 1), ("handleName", "Data")), rect(x0, y0, w, h), "Yes" if not cond else "No", "Hide", "Always", **kw))


def keys(name):
    for k, (q, _, colour, pid, bid, group) in G.keys(name).items():
        touch.append((len(tabs), k, q[0], q[1], q[2] - q[0], q[3] - q[1])); on = asset(k + "_on.png", lambda: lit(q, G.KEY[colour]))
        if pid == "mem":                                 # momentary: what is lit is told by "Memory Lit"
            kids.append(entry(k + " lit", "Image", obj(("version", 2), ("imageType", "Regular"), ("colour", "0"), ("image", on)), rect(q[0], q[1], q[2] - q[0], q[3] - q[1]), "No", "Hide", "Always", invalidating=when(bid, 9, ID["memlit"])))
            button(k, "clear.png", q, ID["mem"], bid, group); continue
        if pid[:2] == "on":                              # A, B, C: lit while the slot holds an effect and is switched on
            fx = ID["fx" + pid[2]]
            kids.append(entry(k + " lit", "Image", obj(("version", 2), ("imageType", "Regular"), ("colour", "0"), ("image", on)), rect(q[0], q[1], q[2] - q[0], q[3] - q[1]), "No", "Hide", "Always", invalidating=["NonZero/" + handle(ID[pid]), "NonZero/" + handle(fx)]))
            button(k, "clear.png", q, ID[pid], bid, group)
            if P[fx]["defaultPlain"]: fg.alpha_composite(assets[on], q[:2])
            continue
        if pid == "fx":
            for s, slot in enumerate("abc"): button("%s %s" % (k, slot), on, q, ID["fx" + slot], bid, group, when(s, 3, ID["slot"]))
            if bid == P[ID["fxa"]]["defaultPlain"]: fg.alpha_composite(assets[on], q[:2])
            continue
        button(k, on, q, ID[pid], bid, group)
        if group > 1 and bid == 0: fg.alpha_composite(assets[on], q[:2])


def light(size, core, colour, power):
    """A patch of lit lights, `size` across (odd), brightest in the middle."""
    dx_, dy_ = G.DOT; n, m_ = size * dx_, size * dy_; s = 3; im = np.zeros((m_ * s, n * s, 4), np.float32); yy, xx = np.mgrid[0:m_ * s, 0:n * s] / s
    soft = np.clip(1 - np.hypot((xx - n / 2) / (n / 2), (yy - m_ / 2) / (m_ / 2)), 0, 1) ** 2 * 0.30 * power; rgb = np.zeros((m_ * s, n * s, 3), np.float32) + colour; al = soft
    for a in range(size):
        for b in range(size):
            r = np.hypot(a - size // 2, b - size // 2); v = power * float(np.exp(-(r / core) ** 2)); cx, cy = (a + 0.5) * dx_, (b + 0.5) * dy_
            m = np.clip(dx_ / 2 - 1.5 - np.abs(xx - cx), 0, 1) * np.clip(dy_ / 2 - 1.5 - np.abs(yy - cy), 0, 1); hot = np.clip(1 - np.hypot((xx - cx) / dx_, (yy - cy) / dy_) * 1.5, 0, 1)
            al = np.maximum(al, m * v); rgb = rgb + (m * hot * v * 0.42)[..., None] * (np.array((255, 255, 255)) - rgb)
    im[..., :3], im[..., 3] = rgb, np.clip(al, 0, 1) * 255
    return Image.fromarray(np.clip(im, 0, 255).astype(np.uint8), "RGBA").resize((n, m_), Image.LANCZOS)


def the_pad():
    x0, y0, x1, y1 = G.PAD; w, h = x1 - x0, y1 - y0
    for k, args_ in ((3, (3, 0.62, (255, 30, 34), 0.50)), (2, (3, 0.75, (255, 34, 36), 0.74)), (1, (3, 0.95, (255, 44, 40), 1.0))):
        f = asset("light%d.png" % k, lambda: light(*args_))
        kids.append(entry("light %d" % k, "XYPad", obj(("version", 1), ("xPositionHandle", handle(ID["l%dx" % k])), ("yPositionHandle", handle(ID["l%dy" % k])), ("image", f)), rect(x0, y0, w, h), "No", "Hide", "Always", invalidating=when(1, 2, ID["lit"])))
        u, v = {1: (5.5, 2.5), 2: (3.5, 3.5), 3: (1.5, 5.5)}[k]; im = assets[f]; fg.alpha_composite(im, (int(x0 + u * G.DOT[0] - im.width / 2), int(y0 + v * G.DOT[1] - im.height / 2)))
    # copies of the plate round the glass, cut where the Q-Link frames of the two knob columns end
    for k, q in enumerate(((x0 - 52, 90, 157, 540), (159, 90, x0, 540), (x1, 90, 625, 540), (627, 90, x1 + 52, 540), (x0, 90, x1, y0), (x0, y1, x1, 540))):
        still("round the glass %d" % (k + 1), asset("round%d.png" % k, lambda: bg.crop(q).convert("RGBA")), q[0], q[1])
    clear, up = asset("clear.png", lambda: Image.new("RGBA", (8, 8))), "ResetOnGestureEnd/"
    kids.append(entry("finger", "XYPad", obj(("version", 1), ("xPositionHandle", up + handle(ID["tx"])), ("yPositionHandle", up + handle(ID["ty"])), ("image", clear)), rect(x0, y0, w, h), "No", "Show", "Always")); touch.append((len(tabs), "finger", x0, y0, w, h))


def info():
    """EFFECTS: what X and Y do on the effect that is being chosen."""
    x0, y0, x1, y1 = G.INFO; w, h = x1 - x0, y1 - y0
    def strip():
        im = Image.new("RGBA", (w, h * 32)); d = ImageDraw.Draw(im); f = font(23)
        for k, t in enumerate(panel.AXES_TEXT):
            a, b = t.split(" / ") if t else ("", "")
            for lab, s, x in (("X", a, 18), ("Y", b, w // 2 + 8)) if t else ():
                d.text((x, h * k + h / 2), lab, font=f, fill=FOCUS, anchor="lm"); d.text((x + 26, h * k + h / 2), s, font=f, fill=RED, anchor="lm")
            if not t: d.text((18, h * k + h / 2), "this effect is off", font=f, fill=RED, anchor="lm")
        return im
    f = asset("info.png", strip)
    for s, slot in enumerate("abc"): kids.append(entry("info " + slot, "Image", film(f, 32), rect(x0, y0, w, h), "No", "Hide", "Always", remap=[("Data", handle(ID["fx" + slot]))], invalidating=when(s, 3, ID["slot"])))
    k = P[ID["fxa"]]["defaultPlain"]; fg.alpha_composite(assets[f].crop((0, h * k, w, h * k + h)), (x0, y0))


def qmap(groups):
    q = {13 + c - 4 * r: v for c, col in enumerate(groups) for r, v in enumerate(col)}
    return Obj(("Q-Link %d" % n, q.get(n, -1)) for n in range(1, 17))


for p in P: p["defaultPlain"] = int(round(panel.params[p["index"]][2]))
for num, (name, key, sub) in enumerate(TABS):
    bg = Image.open(CHASSIS / ("plate_%s.png" % name.lower())).convert("RGBA"); assert bg.size == (G.W, G.H); fg = Image.new("RGBA", bg.size); kids = []
    if name == "PAD": the_pad(); display()
    if name == "EFFECTS": info()
    keys(name); groups, boxes = [], []
    for caption, (fx0, fy0, fx1, fy1), col in G.columns(name):
        for i, q in col:
            if name == "PAD" and i == ID["tail"]: fader(i, q)
            elif not G.is_key(i): cell(i, q)
        groups.append([i for i, _ in col]); boxes.append(rect(col[0][1][0] - 3, col[0][1][1] - 3, col[0][1][2] - col[0][1][0] + 6, col[-1][1][3] - col[0][1][1] + 6))
    file = "page_%d.png" % num; assets[file] = bg.convert("RGB")
    tabs.append(obj(("version", 1), ("tabName", name), ("fnKeyIndex", key), ("fnKeySubIndex", sub), ("componentDefinition", comp([], kids, "ff16181c", bg_image=file)), ("qlinkBoundsData", boxes)))
    links.append(obj(("Tab", key + 1), ("SubTab", sub + 1), ("Bank Direction", "Column"), ("Q-Links", qmap(groups))))
    im = bg.copy(); im.alpha_composite(fg); im.convert("RGB").save(args.preview / ("%d-%s.png" % (num + 1, name))); d = ImageDraw.Draw(im)
    for b in boxes: x, y, w, h = map(int, b.split()); d.rounded_rectangle((x, y, x + w, y + h), 6, outline=(60, 200, 110), width=2)
    im.convert("RGB").save(args.preview / ("%d-%s (Q-Link frames).png" % (num + 1, name)))

for a in range(len(touch)):
    for b in range(a + 1, len(touch)):
        ta, na, ax, ay, aw, ah = touch[a]; tb, nb, bx, by, bw, bh = touch[b]
        if ta == tb and ax < bx + bw and bx < ax + aw and ay < by + bh and by < ay + ah: sys.exit("touch areas overlap on page %d: %s / %s" % (ta + 1, na, nb))
used = {i for page in panel.pages.values() for _, col in page for i in col} | {ID[k] for k in ("slot", "ona", "onb", "onc")}; assert used == set(range(panel.SOUND)), "not on any page: %s" % (set(range(panel.SOUND)) - used)
for n, im in assets.items(): im.save(args.out / n, optimize=True)
print("skin: %d images, live parts unpack to %.1f MB" % (len(assets), sum(i.width * i.height * 4 for n, i in assets.items() if not n.startswith("page_")) / 1e6))
strings = [obj(("key", handle(p["index"])), ("value", p["choices"])) for p in P if p["choices"] and panel.params[p["index"]][6] == "choice"]; top = obj(("version", 1), ("type", "CompleteDescription"))
tui = obj(("version", 1), ("componentDefinitions", obj(("version", 2), ("importFiles", []), ("localComponentDefinitions", [obj(("key", k), ("value", v)) for k, v in defs.items()]))), ("replacementStrings", strings), ("info", top), ("tabs", tabs))
PROGRAM_MODE = [col for _, col in panel.pages["PAD"]]                # the same as the first page
q = obj(("version", 4), ("info", top), ("Screen Mode Q-Links", obj(("version", 4), ("map", links))), ("Program Mode Q-Links", qmap(PROGRAM_MODE)))
for fn, data in (("TUI", obj(("pageData", tui))), ("Q-Links", q)): (args.out / (fn + ".json")).write_text(dump_json(data) + "\n", encoding="utf8")
