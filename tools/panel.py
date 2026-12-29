"""One ordered contract for Mayhemz: the parameter list (order and ids are permanent once released), which page and
Q-Link column each parameter is on, and src/mh_params.h for the engine. tools/make_skin.py imports it to draw the skin.

    python tools/panel.py        writes src/mh_params.h and refreshes plugin.json
"""
import json, pathlib

VERSION = "0.2.0"
UID = "Mhmz"
DESCRIPTION = ("A touch pad full of effects. Slide a finger over the light pad and up to three of 31 effects follow it at once: filters, "
               "echoes, loops, slicers, grains, a brake, reverbs, a vocoder and synths, locked to the song. Hold keeps the sound, Motion "
               "records your finger and loops it, the Tail echoes away when you let go, and eight memories recall whole setups with one tap.")
root = pathlib.Path(__file__).resolve().parents[1]

OFFON = ["Off", "On"]
EFFECTS = ["Off", "Low Pass", "High Pass", "Band Pass", "DJ Filter", "Vowel", "Decimator", "Distortion",
           "Ring Mod", "Flanger", "Phaser", "Chorus", "Pitch Shift", "Slicer", "Wobble", "Auto Pan",
           "Echo", "Tape Echo", "Ping Pong", "Reverse Echo", "Looper", "Reverse Loop", "Pitch Loop", "Grain Shift",
           "Freeze", "Brake", "Reverb", "Big Space", "Vocoder", "Lead Synth", "Siren", "Noise Sweep"]
# what X and Y do, printed on the EFFECTS page's cells
AXES_TEXT = ["", "cutoff / reso", "cutoff / reso", "centre / width", "low - high / reso", "vowel / size", "rate / bits", "tone / drive",
             "pitch / depth", "place / feedbk", "place / feedbk", "speed / depth", "semitones / mix", "speed / length", "speed / tone", "speed / width",
             "time / repeats", "time / repeats", "time / repeats", "time / repeats", "length / tone", "length / tone", "length / pitch", "size / place",
             "spread / tone", "time / end", "decay / mix", "tone / decay", "note / voice", "note / tone", "pitch / speed", "tone / level"]
AXES = ["X Y", "Y X", "X Only", "Y Only"]
FLIP = ["None", "X", "Y", "Both"]
WHEN = ["Pad", "Always", "Never"]
ROUTE = ["Series", "Parallel"]
MOTION = ["Off", "Record", "Play"]
MLEN = ["1 Beat", "2 Beats", "1 Bar", "2 Bars", "4 Bars", "8 Bars"]
MSPEED = ["1/4 x", "1/2 x", "1 x", "2 x", "4 x"]
MDIR = ["Forward", "Reverse", "Swing"]
MSTEP = ["Smooth", "1/32", "1/16", "1/8", "1/4"]
TTIME = ["1/16", "1/8 T", "1/8", "3/16", "1/4", "3/8", "1/2"]
KEYS = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
SCALES = ["Free", "Chromatic", "Major", "Minor", "Penta Maj", "Penta Min", "Blues", "Dorian", "Harm Minor", "Fifths"]
MEMS = ["None", "1", "2", "3", "4", "5", "6", "7", "8"]

pages = {}      # page -> list of columns, each (caption, [parameter indices])
params = []     # (id, name, default, lo, hi, unit, kind, choices, decimals)


def page(label):
    global cols
    cols = pages.setdefault(label, [])


def col(caption):
    global slots
    slots = []
    cols.append((caption, slots))


def add(id, name, val, lo=0, hi=100, unit="%", kind="float", choices=None, dec=0):
    slots.append(len(params))
    params.append((id, name, val, lo, hi, unit, kind, choices, dec))


def choice(id, name, opts, index=0):
    add(id, name, index, 0, len(opts) - 1, "", "choice", opts)


page("RAW")
col("RAW")
add("volume", "Volume", 0, -40, 6, "dB", dec=1)         # parameter 0: the MPC nudges it on every load
choice("fxa", "Effect A", EFFECTS, 4)
choice("fxb", "Effect B", EFFECTS, 0)
choice("fxc", "Effect C", EFFECTS, 0)
add("depth", "Depth", 100)                              # all three effects against the dry sound
add("x", "X", 50, dec=1)
add("y", "Y", 50, dec=1)
add("tail", "Tail", 35)                                 # how long the echo rings after the finger lifts
choice("hold", "Hold", OFFON)
choice("motion", "Motion", MOTION)
choice("mute", "Mute", OFFON)                           # shuts the input: only what rings goes on
choice("write", "Write", OFFON)                         # the next memory key stores instead of recalling
choice("slot", "Pick For", ["A", "B", "C"])             # which effect the EFFECTS page chooses
for s in "abc":
    add("dep" + s, "Depth " + s.upper(), 100)
    choice("axes" + s, "Axes " + s.upper(), AXES)
    choice("flip" + s, "Flip " + s.upper(), FLIP)
    choice("when" + s, "When " + s.upper(), WHEN)
choice("route", "Route", ROUTE)
add("rise", "Rise", 8, 1, 2000, "ms", "log")            # how fast an effect comes in
add("release", "Release", 40, 5, 4000, "ms", "log")     # and goes
add("glide", "Glide", 25, 1, 2000, "ms", "log")         # how fast the sound follows the finger
choice("mlen", "Motion Length", MLEN, 2)
choice("mspeed", "Motion Speed", MSPEED, 2)
choice("mdir", "Direction", MDIR)
choice("mstep", "Motion Steps", MSTEP)
choice("ttime", "Tail Time", TTIME, 3)
add("ttone", "Tail Tone", 60)
add("twide", "Tail Wide", 50)
add("keeplow", "Keep Low", 0, 0, 400, "Hz")             # everything under this never meets an effect
choice("key", "Key", KEYS, 0)
choice("scale", "Scale", SCALES, 5)
add("range", "Range", 2, 1, 4, "oct", "int")            # octaves from left to right
add("synth", "Synth Level", 60)
for s in "abc":                                         # the keys A, B, C on PAD: this effect on or off
    choice("on" + s, "Switch " + s.upper(), OFFON, 1)
SOUND = len(params)

# fingers, keys and lights: not on a Q-Link, not automatable, never kept from a saved project
GRID = 8                                                # lights in a row of the pad
choice("mem", "Memory", MEMS)                           # a memory key was tapped; the engine puts it back
add("tx", "Touch X", 0, 0, 1, "", dec=3)                # back to 0 when the finger lifts
add("ty", "Touch Y", 0, 0, 1, "", dec=3)
for k in (1, 2, 3):                                     # the light and the two places it was before
    add("l%dx" % k, "Light %d X" % k, 0.5, 0, 1, "", dec=3)
    add("l%dy" % k, "Light %d Y" % k, 0.5, 0, 1, "", dec=3)
choice("lit", "Lit", ["Off", "On"])
choice("memlit", "Memory Lit", MEMS)

ID = {p[0]: i for i, p in enumerate(params)}
assert len(ID) == len(params) and len({p[1] for p in params}) == len(params)
del pages["RAW"]
I = lambda *k: [ID[a] for a in k]
FX = ("EFFECTS", I("fxa", "fxb", "fxc", "depth"))
pages["PAD"] = [("LEFT", I("depth", "tail", "hold")), ("RIGHT", I("volume", "motion", "mute", "write")), ("TOUCH", I("x", "y", "glide", "release")), ("EFFECTS", I("fxa", "fxb", "fxc", "keeplow"))]
pages["EFFECTS"] = [FX]
pages["SLOTS"] = [("EFFECT " + s.upper(), I("dep" + s, "axes" + s, "flip" + s, "when" + s)) for s in "abc"] + [("FINGER", I("rise", "release", "glide", "route"))]
pages["MOTION"] = [("MOTION", I("mlen", "mspeed", "mdir", "mstep")), ("TAIL", I("ttime", "ttone", "twide", "keeplow")), ("NOTES", I("key", "scale", "range", "synth"))]
TABS = [("PAD", 0, 0), ("EFFECTS", 1, 0), ("SLOTS", 2, 0), ("MOTION", 3, 0)]
KNOBS = [("x", "X"), ("y", "Y"), ("depth", "Depth")]
SHIFT = [("fxa", "Effect"), ("hold", "Hold"), ("tail", "Tail")]


def generate():
    path = root / "plugin.json"
    kn = lambda l: [{"parameter": ID[i], "label": t} for i, t in l]
    p = {"name": "Mayhemz", "manufacturer": "GreasyCratez", "author": "GreasyCratez", "version": VERSION, "sdk-version": "1.2", "format": "vst2",
         "kind": "effect", "uid": UID, "numInputs": 2, "numOutputs": 2, "category": "Effect", "shortName": "MAYHEMZ",
         "knobs": kn(KNOBS), "shiftKnobs": kn(SHIFT), "file32": "VST/mayhemz-arm32.so", "file64": "VST/mayhemz-arm64.so",
         "description": DESCRIPTION, "url": "https://greasy.wtf/cratez", "license": "MIT"}
    path.write_text(json.dumps(p, indent=2) + "\n")
    src = ["// Written by tools/panel.py: do not edit. The order and the ids are permanent once released.", "#pragma once",
           '#include "mpc_plugin.h"', "namespace mh {", "enum Param { " + ", ".join("k" + a[0] for a in params) + ", Count };",
           "constexpr int kSound = %d, GRID = %d;" % (SOUND, GRID),
           "enum Fx { " + ", ".join("f" + e.replace(" ", "") for e in EFFECTS) + ", FxCount };",
           "inline mpc::Param descriptor(int i) {", "    switch (i) {"]
    for i, (id, name, v, lo, hi, u, k, c, dec) in enumerate(params):
        a = '%s,%s,%s,""' % (lo, hi, v)
        if k in ("float", "log"):
            a += ",%d" % dec
        if k == "choice":
            a = "{" + ",".join(json.dumps(t) for t in c) + "}," + str(v)
        src.append('    case %d: return mpc::%sParam("%s","%s",%s);' % (i, k, id, name, a))
    (root / "src/mh_params.h").write_text("\n".join(src + ["    default: return {};", "    }", "}",
        "constexpr const char* unitOf[] = {" + ",".join('"%s"' % p[5] for p in params) + "};", "}"]) + "\n")
    print("panel: %d parameters (%d sound), %d pages" % (len(params), SOUND, len(TABS)))


if __name__ == "__main__":
    generate()
