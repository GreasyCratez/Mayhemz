"""Builds tests/probe.cpp and runs its parts side by side; the CPU part runs alone.   python tools/run_probe.py [--no-build]"""
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
root = Path(__file__).resolve().parents[1]; os.chdir(root)
sdk = Path(os.environ.get("MPC_SDK", root.parents[1])).resolve(); sys.path.insert(0, str(sdk / "tools"))
from build import find_zig
exe = root / "build" / ("probe" + (".exe" if os.name == "nt" else "")); (root / "build/demo").mkdir(parents=True, exist_ok=True)
if "--no-build" not in sys.argv:
    subprocess.check_call([*find_zig(), "c++", "-std=c++17", "-O2", "-Wall", "-Wextra", "-Wno-misleading-indentation", "-I" + str(sdk / "framework"), "-o", str(exe), "tests/probe.cpp"])
jobs = [["idle"], ["touch"], ["switches"], ["motion"], ["memory"], ["tail"], ["programs"], ["controls"]] + [["fx", str(k), str(k + 8)] for k in (1, 9, 17, 25)] + [["fuzz", str(k), str(k + 30)] for k in range(0, 120, 30)]
def one(j):
    r = subprocess.run([str(exe), *j], stdout=subprocess.PIPE, stderr=subprocess.STDOUT); return r.returncode, "[%s]%s\n" % (" ".join(j), " EXIT %d" % r.returncode if r.returncode else "") + r.stdout.decode(errors="replace")
bad = 0
with ThreadPoolExecutor(6) as pool:
    for code, text in pool.map(one, jobs): print(text, end=""); bad |= code != 0
code, text = one(["cpu"]); print(text, end=""); bad |= code != 0
sys.exit(1 if bad else 0)
