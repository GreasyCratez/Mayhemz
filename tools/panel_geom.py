"""panel_geom.py - where everything sits on Mayhemz's four pages, in final screen pixels (1280 x 628).

The print painter (panel_paint.py), the Blender bake (render_plates.py) and the skin (make_skin.py) all read this file, so
the art, the hardware and the touch areas cannot drift apart. The bake's camera is orthographic, tilted TILT degrees: a
point of the panel's top lands exactly where it is written here.

Everything stands on an oiled butcher-block desk. The boxes are slate metal with real slopes (FACES below): on PAD the glass
sits in a funnel on a raised middle, the two sides fall away from it, the A B C keys stand on a ramp towards the player and
the display's strip leans back up. Beside it a second box, folded along its middle, with two columns of knobs. The other
pages are one wide box each with the same raised middle. A face is a list of (screen x, screen y, height) corners in one plane.
"""
import math
import panel

W, H = 1280, 628
PPU = 100.0
TILT = 15.0
CT = math.cos(math.radians(TILT))
DESK_Z = -0.80                    # the desk: the boxes stand 1.2 units (32 px of front wall) above it
KNOB = (0.33, 0.37)
CAP = 0.56
SWEEP = 270.0
HEADER_Y = 33
COL_TOP, COL_BOT = 56, 572
TAB_H = 25
ROW0, PITCH, CELL_H = 84, 121, 118
WIN_H = 42
PANEL = (57, 64, 73)                              # slate metal
# the coloured line on each black key, and its light
KEY = dict(ink=(206, 212, 218), teal=(38, 200, 176), rose=(255, 52, 64), blue=(70, 142, 255), olive=(176, 210, 60), copper=(255, 140, 40), plum=(186, 110, 255), slate=(150, 168, 190), green=(60, 220, 110))
RUBBER = (20, 21, 24)
PAGES = [t[0] for t in panel.TABS]
PARAMS = panel.params
COLUMNS = dict(panel.pages)
ID = panel.ID

TOP, FRONT = 20, 576
DOT = (49, 42)                                    # one light's place on the glass: 8 x 8 blocks
PAD = (196, 148, 588, 484)
FUNNEL = (185, 138, 599, 494)                     # the upper edge of the slopes that fall to the glass
RAISED = 0.68                                     # the raised middle; the sides' inner edge is at 0.42
SINK = 0.13                                       # how far the glass lies below the raised middle
DISPLAY = (192, 26, 424, 74)
FADER = (60, 246, 466)                            # the slot: x, top, bottom
FADER_CAP = (52, 30)
FADER_GLASS = (92, 338, 150, 368)
MEM = [(192 + 50 * k, 82, 192 + 50 * k + 48, 130) for k in range(8)]
SHOW = [(188 + 137 * k, 510, 188 + 137 * k + 134, 566) for k in range(3)]
GRID_FRAME = (304, COL_TOP, 1236, COL_BOT)
SLOT_KEYS = [(309 + 104 * k, 86, 309 + 104 * k + 98, 136) for k in range(3)]
INFO = (628, 86, 1222, 136)                       # what X and Y do on the chosen effect
FX_KEYS = [(309 + 114 * (k % 8) + k % 8 // 2, 148 + 105 * (k // 8), 309 + 114 * (k % 8) + k % 8 // 2 + 110, 148 + 105 * (k // 8) + 100) for k in range(32)]
GUIDE_FRAME = (996, COL_TOP, 1240, COL_BOT)

# PAD's own two columns stand on the box itself: (frame, [control rectangle])
STRIPS = [((28, 78, 157, 572), [(30, 80, 154, 208), (30, 214, 154, 480), (30, 490, 154, 566)]),
          ((627, 78, 756, 572), [(630, 80, 754, 176), (630, 182, 754, 364), (630, 374, 754, 466), (630, 474, 754, 566)])]
SUBTITLE = {"PAD": "one finger, three effects", "EFFECTS": "pick A, B and C", "SLOTS": "how each effect follows the finger", "MOTION": "record it, loop it, let it ring"}
WINDOW = {"EFFECTS": (GRID_FRAME, "CHOOSE"), "MOTION": (GUIDE_FRAME, "HOW TO")}
GUIDE = ["1  Tap REC on PAD.", "2  Draw. It starts with", "    your finger.", "3  It loops by itself.", "", "Lift your finger and the", "Tail echoes away.", "", "WRITE, then 1 to 8,", "stores a memory."]
NAMES = {"fxa": "EFFECT A", "fxb": "EFFECT B", "fxc": "EFFECT C", "mlen": "LENGTH", "mspeed": "SPEED", "mdir": "DIRECTION", "mstep": "STEPS", "ttime": "TIME", "ttone": "TONE", "twide": "WIDE", "synth": "LEVEL"}


def short(i):
    pid = PARAMS[i][0]
    if pid in NAMES:
        return NAMES[pid]
    n = PARAMS[i][1]
    return (n[:-2] if n[-2:] in (" A", " B", " C") else n).upper()


def columns(page):
    """[(caption, frame rectangle, [(parameter index, cell rectangle)])] for a page's Q-Link columns."""
    if page == "PAD":
        out = [(cap, STRIPS[k][0], list(zip(ids, STRIPS[k][1]))) for k, (cap, ids) in enumerate(COLUMNS[page][:2])]
        for (cap, ids), a in zip(COLUMNS[page][2:], (797, 1029)):
            out.append((cap, (a, 20, a + 218, 572), [(i, (a + 2, 48 + 129 * r, a + 216, 48 + 129 * r + 124)) for r, i in enumerate(ids)]))
        return out
    xs = [(38, 282)] if page == "EFFECTS" else [(38, 282), (314, 634), (646, 966), (996, 1240)]
    return [(cap, (a, COL_TOP, b, COL_BOT), [(i, (a + 5, ROW0 + PITCH * r, b - 5, ROW0 + PITCH * r + CELL_H)) for r, i in enumerate(ids)])
            for (cap, ids), (a, b) in zip(COLUMNS[page], xs)]


def on_box(page, k):
    """Is this one of the two columns that stand on the PAD box (no printed frame, no tab)?"""
    return page == "PAD" and k < 2


def is_key(i):
    return PARAMS[i][0] in ("hold", "motion", "mute", "write")


def cells(page):
    """Every knob cell of a page."""
    return [q for _, _, col in columns(page) for q in col if not is_key(q[0]) and not (page == "PAD" and PARAMS[q[0]][0] == "tail")]


def parts(cell):
    x0, y0, x1, y1 = cell
    if x1 - x0 < 140:                             # on the box: name over knob over glass
        mid = (x0 + x1) // 2
        return dict(knob=(mid, y0 + 64), name=(mid, y0 + 7), window=(x0 + 12, y0 + 102, x1 - 12, y0 + 128) if y1 - y0 > 110 else None)
    left = 90 if x1 - x0 < 230 else 94 if x1 - x0 < 250 else 100
    y0 += (y1 - y0 - CELL_H) // 2
    return dict(knob=(x0 + 47, y0 + 64), name=(x0 + left + 4, y0 + 34), window=(x0 + left, y0 + 54, x1 - 5, y0 + 54 + WIN_H))



def keys(page):
    """name -> (rectangle, text, colour, parameter id, button number, buttons in the group)"""
    out = {}
    if page == "PAD":
        for i, (x0, y0, x1, y1) in [q for _, _, col in columns(page) for q in col if is_key(q[0])]:
            pid = PARAMS[i][0]
            if pid == "motion":
                for k, t in enumerate(("OFF", "REC", "PLAY")):
                    out["motion%d" % k] = ((x0 + 6, y0 + 26 + 53 * k, x1 - 6, y0 + 26 + 53 * k + 49), t, ("ink", "rose", "green")[k], pid, k, 3)
            else:
                out[pid] = ((x0 + 6, y0 + 4, x1 - 6, y1 - 4), PARAMS[i][1].upper(), {"hold": "rose", "mute": "ink", "write": "copper"}[pid], pid, 1, 1)
        for k, q in enumerate(MEM):
            out["mem%d" % (k + 1)] = (q, str(k + 1), "rose", "mem", k + 1, 9)
        for k, q in enumerate(SHOW):
            out["show%d" % k] = (q, "ABC"[k], ("green", "rose", "copper")[k], "on" + "abc"[k], 1, 1)     # on / off
    if page == "EFFECTS":
        for k, q in enumerate(SLOT_KEYS):
            out["slot%d" % k] = (q, "ABC"[k], ("green", "rose", "copper")[k], "slot", k, 3)
        for k, q in enumerate(FX_KEYS):
            out["fx%02d" % k] = (q, panel.EFFECTS[k].upper(), FAMILY[k], "fx", k, 32)
    return out


FAMILY = ["ink"] + ["teal"] * 5 + ["rose"] * 3 + ["blue"] * 4 + ["olive"] * 3 + ["copper"] * 4 + ["plum"] * 5 + ["slate"] + ["blue"] * 2 + ["rose"] * 4


# ---- the metal ------------------------------------------------------------------------------------------------------
def faces(page):
    """[(outline (px, py, z) clockwise from the back left, [faces], (side, back, front) skirt width, skirt drop)] per box."""
    lo, mid, hi = 0.26, 0.42, RAISED              # outer edge of a side, its inner edge, the raised middle
    if page == "PAD":
        a, b, c, d, e, f = 28, 158, 180, 604, 626, 756
        t, u, v, w = TOP, 134, 500, FRONT         # back edge, fold behind the glass, fold before the ramp, front edge
        up = hi + 0.15
        fx0, fy0, fx1, fy1 = FUNNEL
        out = [(a, t, lo), (b, t, mid), (c, t, up), (d, t, up), (e, t, mid), (f, t, lo), (f, w, lo), (e, w, mid), (b, w, mid), (a, w, lo)]
        fs = [[(a, t, lo), (b, t, mid), (b, u, mid), (b, v, mid), (b, w, mid), (a, w, lo)],
              [(e, t, mid), (f, t, lo), (f, w, lo), (e, w, mid), (e, v, mid), (e, u, mid)],
              [(c, t, up), (d, t, up), (d, u, hi), (c, u, hi)],
              [(b, t, mid), (c, t, up), (c, u, hi), (b, u, mid)], [(d, t, up), (e, t, mid), (e, u, mid), (d, u, hi)],
              [(b, u, mid), (c, u, hi), (c, v, hi), (b, v, mid)], [(d, u, hi), (e, u, mid), (e, v, mid), (d, v, hi)],
              [(b, v, mid), (c, v, hi), (b, w, mid)], [(d, v, hi), (e, v, mid), (e, w, mid)],
              [(c, v, hi), (d, v, hi), (e, w, mid), (b, w, mid)],
              [(c, u, hi), (d, u, hi), (fx1, fy0, hi), (fx0, fy0, hi)], [(d, u, hi), (d, v, hi), (fx1, fy1, hi), (fx1, fy0, hi)],
              [(d, v, hi), (c, v, hi), (fx0, fy1, hi), (fx1, fy1, hi)], [(c, v, hi), (c, u, hi), (fx0, fy0, hi), (fx0, fy1, hi)]]
        r = [(796, lo), (1016, 0.52), (1028, 0.52), (1248, lo)]
        t2, w2 = TOP, 564
        out2 = [(x, t2, z) for x, z in r] + [(x, w2, z) for x, z in reversed(r)]
        fs2 = [[(p[0], t2, p[1]), (q[0], t2, q[1]), (q[0], w2, q[1]), (p[0], w2, p[1])] for p, q in zip(r, r[1:])]
        return [(out, fs, (10, 8, 13), 0.15), (out2, fs2, (12, 8, 25), 0.27)]
    a, b, c, d, e, f, t, u, v, w = 30, 286, 304, 976, 994, 1250, 16, 50, 60, 572
    up = hi + 0.05
    left = [[(a, v, lo), (b, v, mid), (b, w, mid), (a, w, lo)], [(b, v, mid), (c, u, hi), (c, w, hi), (b, w, mid)]]
    if page == "EFFECTS":
        out = [(a, t, up), (f, t, up), (f, u, hi), (f, w, hi), (c, w, hi), (b, w, mid), (a, w, lo), (a, v, lo), (a, u, hi)]
        fs = left + [[(a, t, up), (f, t, up), (f, u, hi), (c, u, hi), (a, u, hi)], [(a, u, hi), (c, u, hi), (b, v, mid), (a, v, lo)],
                     [(c, u, hi), (f, u, hi), (f, w, hi), (c, w, hi)]]
    else:
        out = [(a, t, up), (f, t, up), (f, u, hi), (f, v, lo), (f, w, lo), (e, w, mid), (d, w, hi), (c, w, hi), (b, w, mid), (a, w, lo), (a, v, lo), (a, u, hi)]
        fs = left + [[(a, t, up), (f, t, up), (f, u, hi), (d, u, hi), (c, u, hi), (a, u, hi)], [(a, u, hi), (c, u, hi), (b, v, mid), (a, v, lo)],
                     [(c, u, hi), (d, u, hi), (d, w, hi), (c, w, hi)], [(d, u, hi), (f, u, hi), (f, v, lo), (e, v, mid)],
                     [(d, u, hi), (e, v, mid), (e, w, mid), (d, w, hi)], [(e, v, mid), (f, v, lo), (f, w, lo), (e, w, mid)]]
    return [(out, fs, (12, 6, 16), 0.20)]
