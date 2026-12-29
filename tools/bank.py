"""Mayhemz factory programs and the eight factory memories: the source of truth. Writes src/mh_bank.h.

    python tools/bank.py

Program 0 is the default: a DJ filter, so all six Knob FX knobs do something at once. Names are plain words.
"""
import pathlib
import panel
root = pathlib.Path(__file__).resolve().parents[1]


def P(name, a, b="Off", c="Off", **kw):
    v = dict(fxa=a, fxb=b, fxc=c, **kw); out = {}
    for k, x in v.items():
        p = panel.params[panel.ID[k]]
        if isinstance(x, str):
            assert x in p[7], (name, k, x); x = p[7].index(x)
        assert p[3] <= x <= p[4], (name, k, x); out[k] = x
    assert len(name) <= 24 and len(out) <= 24, name
    return name, out


PROGRAMS = [
    P("Mayhemz", "DJ Filter"),
    # ---- one effect ----
    P("Catch The Echo", "Echo", tail=0, x=45, y=60), P("Loop It Smaller", "Looper", tail=20, y=100), P("Roll Up The Stairs", "Pitch Loop", tail=30),
    P("Power Cut", "Brake", tail=0, x=35, y=0, release=15), P("Crushed Tin", "Decimator", tail=25), P("Chopped Bar", "Slicer", tail=20, y=60),
    P("Jet Overhead", "Flanger", tail=40), P("Wet Wobble", "Wobble", keeplow=90), P("Slow Tape", "Tape Echo", glide=60), P("Talking Hand", "Vowel", tail=45),
    P("Robot On A String", "Vocoder", scale="Penta Min", tail=30), P("Ice Hold", "Freeze", release=600, tail=0), P("Sand And Glass", "Grain Shift", tail=30), P("Walk Backwards", "Reverse Loop", y=100),
    # ---- two at once ----
    P("Filter Into Echo", "Low Pass", "Echo", axesb="Y X", tail=0), P("Build And Drop", "High Pass", "Reverb", flipb="None", tail=60), P("Looped And Sliced", "Looper", "Slicer", axesb="Y X", y=100),
    P("Broken Radio", "Decimator", "Band Pass", axesb="Y X", tail=30), P("Phaser Dub", "Phaser", "Tape Echo", axesb="Y X", release=300), P("Ring Of Echoes", "Ring Mod", "Ping Pong", depa=60, tail=0),
    P("Pitch Rain", "Pitch Shift", "Reverse Echo", tail=20), P("Frozen Room", "Freeze", "Big Space", release=1200, tail=0), P("Melting Record", "Brake", "Reverb", x=60, y=10, axesb="X Only", tail=50),
    # ---- three at once ----
    P("Total Mayhem", "Pitch Loop", "Decimator", "Ping Pong", depb=60, axesb="Y X", tail=50), P("Storm Front", "Noise Sweep", "Flanger", "Big Space", tail=70, synth=45), P("Last Train", "Grain Shift", "Band Pass", "Tape Echo", axesb="Y X", tail=60),
    P("Three Doors", "Low Pass", "Phaser", "Auto Pan", axesb="Y X", axesc="X Only"), P("Side By Side", "Pitch Shift", "Echo", "Vowel", route="Parallel", depa=60, depb=60, depc=60),
    # ---- the pad plays notes ----
    P("Lead In The Dark", "Lead Synth", "Echo", axesb="Y Only", tail=60, scale="Minor"), P("Air Raid Dub", "Siren", "Tape Echo", axesb="Y Only", tail=80, synth=50), P("Choir Of One", "Vocoder", "Chorus", "Reverb", scale="Dorian", tail=40),
    # ---- held ----
    P("Hands Free Filter", "DJ Filter", "Phaser", hold="On", x=38, y=45, axesb="Y X", depb=50), P("Always In A Hall", "Reverb", "Looper", whena="Always", depa=35, y=60, tail=25),
]
MEMORIES = [
    P("1", "DJ Filter"), P("2", "Echo", x=45, y=60, tail=0), P("3", "Looper", y=100, tail=20), P("4", "Slicer", y=60, tail=20),
    P("5", "Brake", x=35, y=0, tail=0, release=15), P("6", "Decimator", "Ping Pong", axesb="Y X", tail=30), P("7", "Grain Shift", "Reverb", tail=40), P("8", "Lead Synth", "Echo", axesb="Y Only", tail=60),
]


def main():
    assert len({n for n, _ in PROGRAMS}) == len(PROGRAMS)
    out = ["// Written by tools/bank.py: do not edit.", "#pragma once", '#include "mh_params.h"', "namespace mh {", "struct BankValue { int id; float value; };",
           "struct BankProgram { const char* name; int count; BankValue values[24]; };"]
    for title, bank in (("factoryBank", PROGRAMS), ("factoryMemory", MEMORIES)):
        out.append("static const BankProgram %s[] = {" % title)
        out += ['    {"%s", %d, {%s}},' % (n, len(v), ", ".join("{k%s, %g}" % q for q in v.items())) for n, v in bank] + ["};"]
    (root / "src/mh_bank.h").write_text("\n".join(out + ["}"]) + "\n"); print("bank: %d programs, %d memories" % (len(PROGRAMS), len(MEMORIES)))


if __name__ == "__main__":
    main()
