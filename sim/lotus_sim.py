"""effect.cpp on this computer: the same code as on the pedal, with a stub for
libDaisy. Levels are in volts at the jacks (full scale 2.94 V,
flowerbox/docs/pedal-kit.md)."""

import ctypes
import shutil
import subprocess
import tempfile
from pathlib import Path

import numpy as np

FS = 48000
FULL_SCALE = 2.94
ORDERS = ["delay", "bloom", "reverb"]
KNOBS = ["level", "mix", "decay", "space", "time", "tone"]
TOP = Path(__file__).resolve().parent.parent
_dir = tempfile.TemporaryDirectory(prefix="lotus-sim-")
_lib = None


def build(sources=TOP):
    lib = Path(_dir.name) / "sim.so"
    fb = TOP / "flowerbox"
    subprocess.run(
        ["g++", "-std=gnu++17", "-O2", "-Wall", "-shared", "-fPIC", "-o", lib,
         *(sources / f for f in ("effect.cpp", "tape.cpp", "plate.cpp", "diffuser.cpp")),
         TOP / "sim/sim.cpp", f"-I{TOP / 'sim/stub'}", f"-I{sources}", f"-I{fb / 'core'}",
         "-isystem", fb / "lib/DaisySP/Source"], check=True)
    return lib


def ms_knob(ms):
    return float(np.log(ms / 40) / np.log(25))


class Pedal:
    """A freshly started pedal, wet only, tone open, level at noon."""

    _count = 0

    def __init__(self, **controls):
        global _lib
        _lib = _lib or build()
        # A copy per pedal: the effect keeps its state in global variables
        Pedal._count += 1
        path = Path(_dir.name) / f"sim-{Pedal._count}.so"
        shutil.copy(_lib, path)
        self.lib = ctypes.CDLL(str(path))
        path.unlink()
        self.c = {"level": 0.5, "mix": 1.0, "decay": 0.5, "space": 0.5, "time": 0.5,
                  "tone": 1.0, "order": "bloom", "tap": 0, "fx": True}
        self.lib.sim_init()
        self.set(**controls)
        self.run(np.zeros(3 * FS))  # let the time settle

    def set(self, **controls):
        assert set(controls) <= set(self.c), controls
        self.c.update(controls)
        knobs = (ctypes.c_float * 6)(*(self.c[k] for k in KNOBS))
        self.lib.sim_set(knobs, ORDERS.index(self.c["order"]), self.c["tap"], self.c["fx"])

    def run(self, volts):
        n = -(-len(volts) // 48) * 48
        x = np.zeros(n, np.float32)
        x[: len(volts)] = np.asarray(volts) / FULL_SCALE
        y = np.zeros(n, np.float32)
        ptr = ctypes.POINTER(ctypes.c_float)
        self.lib.sim_run(x.ctypes.data_as(ptr), y.ctypes.data_as(ptr), n)
        return y.astype(float) * FULL_SCALE
