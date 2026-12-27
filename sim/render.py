"""Writes WAV files of lotus playing a plucked phrase, to listen to on the
computer, in build/renders/:

    .venv/bin/python sim/render.py
"""

import wave
from concurrent.futures import ThreadPoolExecutor

import numpy as np

from lotus_sim import FS, ORDERS, TOP, Pedal, ms_knob

OUT = TOP / "build/renders"


def pluck(hz, seconds, rng):
    """Karplus-Strong string."""
    n = int(FS / hz)
    s = np.convolve(rng.uniform(-1, 1, n + 8), np.ones(8) / 8, "valid")[:n]
    out = []
    for _ in range(int(seconds * hz)):
        out.append(s)
        s = 0.998 * (0.7 * s + 0.3 * np.roll(s, 1))
    return np.concatenate(out)


def phrase():
    """Two muted notes, a short line, and a chord left to ring. About 0.15 V."""
    rng = np.random.default_rng(1)
    x = np.zeros(13 * FS)

    def play(at, hz, length, gain=1.0):
        s = pluck(hz, length, rng)
        fade = int(0.02 * FS)
        s[-fade:] *= np.linspace(1, 0, fade)
        i = int(at * FS)
        x[i : i + len(s)] += gain * s

    play(0.1, 196.0, 0.12)
    play(1.6, 293.7, 0.12)
    for i, hz in enumerate((329.6, 392.0, 440.0, 587.3)):
        play(3.1 + 0.35 * i, hz, 0.33)
    for i, hz in enumerate((82.4, 123.5, 164.8, 207.7, 246.9, 329.6)):
        play(5.6 + 0.025 * i, hz, 1.8, 0.6)
    return 0.15 * x / np.max(np.abs(x))


def save(name, volts):
    y = np.clip(volts / 0.5, -1, 1)  # the same scale for every file
    with wave.open(str(OUT / name), "wb") as f:
        f.setnchannels(1)
        f.setsampwidth(2)
        f.setframerate(FS)
        f.writeframes((y * 32767).astype("<i2").tobytes())


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    x = phrase()
    save("0-dry.wav", x)
    jobs = {"1-echo-space-down.wav": dict(order="bloom", space=0.0, time=ms_knob(350))}
    for t in (120, 350):
        for space in (0.5, 1.0):
            for i, o in enumerate(ORDERS):
                name = f"{'2-short' if t == 120 else '3-long'}-{t}ms-space-{space:g}-{i + 1}-{o}.wav"
                jobs[name] = dict(order=o, space=space, time=ms_knob(t))
    for i, o in enumerate(ORDERS):
        jobs[f"4-vast-600ms-decay-0.8-{i + 1}-{o}.wav"] = dict(
            order=o, space=0.8, time=ms_knob(600), decay=0.8)
    pedals = {name: Pedal(**{"mix": 0.5, "decay": 0.6, **c}) for name, c in jobs.items()}
    with ThreadPoolExecutor() as pool:
        for name, y in zip(pedals, pool.map(lambda p: p.run(x), pedals.values())):
            save(name, y)
            print(f"{name:45} peak {np.max(np.abs(y)):.2f} V")


if __name__ == "__main__":
    main()
