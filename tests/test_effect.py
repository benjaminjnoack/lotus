"""Bench tests of lotus (README.md "Controls"), run by `make test` after the
tests every pedal shares: flowerbox/docs/testing.md. sim/test_sim.py checks
more, on the computer.

Echoes are timed with a short burst that repeats once per capture. Levels,
filters and decays are measured with noise over whole bands, because a steady
tone lands on a random point of a reverb's response. The noise repeats every
81.92 ms, the length of one capture, so its tones fall on FFT bins (scope.py,
multitone)."""

import math
import time

import numpy as np
import pytest

import scope
from pedal_test import BYPASS_THD_PCT

FS = 48000.0
ORDERS = ["delay", "bloom", "reverb"]


def db(power_ratio):
    return 10 * np.log10(power_ratio)


def knob_ms(knob):
    return 40.0 * 25 ** knob


def ms_knob(ms):
    return math.log(ms / 40.0) / math.log(25)


# ------------------------------------------------------------------ echoes

BURST_HZ, BURST_S = 300.0, 0.02


def envelope(dev, seconds, periods=1.5):
    """Envelope at J3 (V), as (values, sample rate), from the peak of a 20 ms
    burst played every `seconds`. The dry signal must be the loudest."""
    fs, n = dev.set_rate(8192 / seconds, 8192)
    t = np.arange(scope.AWG_N) * n / fs / scope.AWG_N
    wave = np.sin(2 * np.pi * BURST_HZ * t) * np.sin(np.pi * t / BURST_S) ** 2
    dev.custom(np.where(t < BURST_S, wave, 0), fs / n, 0.15)
    time.sleep(periods * seconds + 0.3)
    x = dev.acquire(n)[0]
    spectrum = np.fft.fft(x - x.mean())
    f = np.abs(np.fft.fftfreq(n, 1 / fs))
    spectrum[(f < 150) | (f > 450)] = 0
    spectrum[n // 2:] = 0
    env = 2 * np.abs(np.fft.ifft(spectrum))
    return np.roll(env, -int(np.argmax(env))), fs


def echo_at(env, fs, ms, width=0.3):
    """(time in ms, height in V) of the highest point within +-width of ms."""
    a, b = int(ms * (1 - width) * fs / 1000), int(ms * (1 + width) * fs / 1000)
    i = a + int(np.argmax(env[a:b]))
    return 1000 * i / fs, env[i]


@pytest.mark.parametrize("knob,order", [(0.0, "delay"), (0.5, "bloom"), (1.0, "reverb")])
def test_time(pedal, bench, check, knob, order):
    """One echo, 40 ms to 1 s later. The tape changes speed slowly."""
    pedal.set("order", order)
    pedal.set("mix", 0.4)
    pedal.set("time", knob)
    want = knob_ms(knob)
    time.sleep(2.5)
    env, fs = envelope(bench.dev, max(0.25, 1.6 * want / 1000), periods=2.5)
    ms, _ = echo_at(env, fs, want)
    check("error_ms", ms - want, -2, 2)


def test_tap(pedal, bench, check):
    """Taps set the time until the knob moves by more than 2%. The gaps come
    from this computer, so they are measured."""
    pedal.set("mix", 0.4)
    at = []
    for value in "baba":
        pedal.set("tap", value)
        at.append(time.monotonic())
        time.sleep(0.6)
    gap = 1000 * (at[-1] - at[0]) / 3
    try:
        env, fs = envelope(bench.dev, 1.2, periods=2)
        check("tapped_error_ms", echo_at(env, fs, gap)[0] - gap, -8, 8)
        pedal.set("time", 0.51)
        env, fs = envelope(bench.dev, 1.2, periods=2)
        check("still_tapped_ms", echo_at(env, fs, gap)[0] - gap, -8, 8)
    finally:
        pedal.set("time", 0.6)
    env, fs = envelope(bench.dev, 1.2, periods=2)
    check("knob_error_ms", echo_at(env, fs, knob_ms(0.6))[0] - knob_ms(0.6), -2, 2)


def test_space_down_is_the_same_echo(pedal, bench, check):
    """With Space down the order makes no difference, echo by echo."""
    pedal.set("mix", 0.4)
    pedal.set("decay", 0.5)
    heights = {}
    for order in ORDERS:
        pedal.set("order", order)
        env, fs = envelope(bench.dev, 1.6, periods=2)
        heights[order] = [echo_at(env, fs, 200 * n, 0.3 / n)[1] for n in (1, 2, 3)]
    h = heights["bloom"]
    want = 10 ** (-3 * 0.2 / rt60_s(0.5))
    check("second", h[1] / h[0], want - 0.04, want + 0.04)
    check("third", h[2] / h[1], want - 0.04, want + 0.04)
    for order in ("delay", "reverb"):
        check(f"{order}_error", max(abs(x / y - 1) for x, y in zip(heights[order], h)), 0, 0.05)


def test_reverb_at_once(pedal, bench, check):
    """Between the note and its first echo only the reverb order sounds. Level
    from 80 to 270 ms, against the note's."""
    pedal.set("mix", 0.5)
    pedal.set("space", 1.0)
    pedal.set("decay", 0.4)
    pedal.set("time", ms_knob(300))
    time.sleep(1.5)
    for order, limits in (("delay", (-90, -50)), ("bloom", (-90, -50)), ("reverb", (-26, -15))):
        pedal.set("order", order)
        env, fs = envelope(bench.dev, 3.0, periods=2)
        gap = env[int(0.08 * fs):int(0.27 * fs)]
        check(f"{order}_db", db(np.mean(gap ** 2) / env[0] ** 2), *limits)


def test_bloom_opens(pedal, bench, check):
    """The first echo is as sharp as the note, the second is spread out, the
    third more, and all stay on the beat."""
    pedal.set("space", 0.6)
    pedal.set("decay", 0.6)
    pedal.set("time", ms_knob(300))
    pedal.set("mix", 0.3)
    time.sleep(1.5)
    env, fs = envelope(bench.dev, 3.2, periods=2)
    t = 1000 * np.arange(len(env)) / fs
    width = []
    for n in (1, 2, 3):
        w = (t > (n - 0.5) * 300) & (t < (n + 0.5) * 300)
        e = env[w] ** 2 / np.sum(env[w] ** 2)
        centre = np.sum(e * t[w])
        width.append(np.sqrt(np.sum(e * (t[w] - centre) ** 2)))
        check(f"echo_{n}_late_ms", centre - 300 * n, -15, 15)
    check("width_1_ms", width[0], 0, 6)
    check("width_2_ms", width[1], 28, 48)
    check("width_3_ms", width[2], 55, 90)


def capture(dev, seconds):
    fs, n = dev.set_rate(8192 / seconds, 8192)
    x = dev.acquire(n)[0]
    return x - x.mean(), fs


# What the decay knob asks for: core's 0.3 to 10 s, reached at 0.9.
def rt60_s(knob):
    return 0.3 * (10 / 0.3) ** min(knob / 0.9, 1)


def rt60(dev, seconds):
    """Stop W1 and fit the slope of the level, in 40 ms steps, down to 10 dB
    above the noise: seconds to fall by 60 dB."""
    dev.tone_off()
    x, fs = capture(dev, seconds)
    w = int(0.04 * fs)
    level = db(np.mean(x[:len(x) // w * w].reshape(-1, w) ** 2, axis=1) + 1e-12)
    quiet = np.nonzero(level < -58)[0]
    end = quiet[0] if len(quiet) else len(level)
    assert end >= 4, "no tail to measure"
    return -60 / np.polyfit(np.arange(1, end) * w / fs, level[1:end], 1)[0]


@pytest.mark.parametrize("ms", [60, 300])
@pytest.mark.parametrize("order", ORDERS)
def test_decay(pedal, noise, check, order, ms):
    """RT60 at 200 Hz-1 kHz, the same at any time setting."""
    pedal.set("order", order)
    pedal.set("space", 0.6)
    pedal.set("decay", 0.5)
    pedal.set("time", ms_knob(ms))
    noise.play(200, 1000)
    time.sleep(3)
    check("rt60_s", rt60(noise.dev, 2.0), *(np.array([0.8, 1.45]) * rt60_s(0.5)))


@pytest.mark.parametrize("order", ORDERS)
def test_runaway(pedal, bench, check, order):
    """Full decay runs away to a steady level, 0.46 to 0.74 V in two runs;
    switching off stops it."""
    pedal.set("order", order)
    pedal.set("space", 0.5)
    pedal.set("time", 0.0)
    pedal.set("decay", 1.0)
    bench.tone(freq=700)
    bench.dev.tone_off()
    time.sleep(5)  # 125 times round the loop
    peaks = []
    for _ in range(2):
        x, _ = capture(bench.dev, 0.5)
        peaks.append(np.max(np.abs(x)))
        time.sleep(1)
    check("peak_v", peaks[1], 0.25, 0.9)
    check("growth", peaks[1] / peaks[0], 0.6, 1.6)
    pedal.set("fx", "off")
    time.sleep(1.5)
    pedal.set("decay", 0.7)  # at 1 it would start again from the noise
    pedal.set("fx", "on")
    check("after_off_mv", 1000 * bench.noise()["rms"], 0, 0.8)


def test_order_change_and_bypass(pedal, noise, check):
    """Changing order keeps what was played ringing; bypass cuts it, for good
    once everything has emptied."""
    pedal.set("space", 0.7)
    pedal.set("decay", 0.8)
    noise.play(100, 4000)
    time.sleep(2)
    noise.dev.tone_off()
    for name, value in (("order", "reverb"), ("order", "delay"), ("fx", "off")):
        pedal.set(name, value)
        # A step from cutting the tail settles in 0.25 s (verb-garden's
        # STATUS.md, 2026-12-27)
        time.sleep(0.3 if value == "off" else 0.05)
        x, _ = capture(noise.dev, 0.2)
        check(f"{value}_mv", 1000 * np.sqrt(np.mean(x ** 2)), *((0, 0.6) if value == "off" else (10, 1000)))
    time.sleep(1.2)
    pedal.set("fx", "on")
    time.sleep(0.3)
    x, _ = capture(noise.dev, 0.2)
    check("on_again_mv", 1000 * np.sqrt(np.mean(x ** 2)), 0, 0.8)


# --------------------------------------------------------------- character

class Noise:
    """Noise with equal power in every octave, and its power at J3."""

    def __init__(self, dev):
        self.dev = dev

    def play(self, lo, hi, amp=0.3):
        f_rep = scope.MT_FS / scope.MT_N
        self.bins = np.arange(math.ceil(lo / f_rep), int(hi / f_rep) + 1)
        self.freqs = self.bins * f_rep
        phase = np.random.default_rng(1).uniform(0, 2 * np.pi, len(self.bins))
        i = np.arange(scope.AWG_N)[:, None]
        x = (np.cos(2 * np.pi * self.bins * i / scope.AWG_N + phase) / np.sqrt(self.bins)).sum(axis=1)
        self.dev.custom(x / np.max(np.abs(x)), f_rep, amp)

    def power(self, settle=0.8, captures=10):
        time.sleep(settle)
        fs, n = self.dev.set_rate(scope.MT_FS, scope.MT_N)
        assert (round(fs), n) == (scope.MT_FS, scope.MT_N), f"scope gave {fs} Hz, {n} samples"
        total = np.zeros(len(self.bins))
        for _ in range(captures):
            total += np.abs(np.fft.rfft(self.dev.acquire(n)[0])[self.bins]) ** 2
        return total / captures


@pytest.fixture
def noise(bench):
    return Noise(bench.dev)


def one_pole(f, hz):
    """OnePole in echo.cpp, low-pass."""
    a = 1 - math.exp(-2 * math.pi * hz / FS)
    return a / (1 - (1 - a) * np.exp(-2j * np.pi * f / FS))


def band_errors(f, got, want):
    band = np.digitize(f, np.geomspace(f[0], f[-1], 7)[1:-1])
    return db(np.bincount(band, got) / np.bincount(band, want))


def tape_power(f):
    return np.abs(one_pole(f, 5000) * (1 - one_pole(f, 100))) ** 2


def test_echo_filters(pedal, noise, check):
    """One echo against the tape's filters, and lighter ones at 40 ms, in six
    bands."""
    noise.play(60, 8000)
    f = noise.freqs
    echo = noise.power()
    pedal.set("time", 0.0)
    # At 40 ms there is a second echo even with Decay down, so only compare
    # the treble with the middle.
    short = noise.power(settle=2.5)
    pedal.set("fx", "off")
    dry = noise.power()
    err = band_errors(f, echo, dry * tape_power(f) * np.abs(one_pole(f, 12000) * (1 - one_pole(f, 20))) ** 2)
    check("error_db", np.max(np.abs(err)), 0, 0.7)

    def treble(p):
        return db((p / dry)[f > 5000].mean() / (p / dry)[(f > 400) & (f < 2000)].mean())

    check("treble_200ms_db", treble(echo), -5.8, -4.2)
    check("treble_40ms_db", treble(short), -3.4, -1.8)


@pytest.mark.parametrize("space", [0.5, 1.0])
def test_loudness(pedal, noise, check, space):
    """The orders are about equally loud, and as loud as bypass."""
    pedal.set("space", space)
    pedal.set("decay", 0.5)
    noise.play(100, 4000)
    got = {}
    for order in ORDERS:
        pedal.set("order", order)
        got[order] = noise.power(settle=2.5, captures=20).sum()
    pedal.set("fx", "off")
    dry = noise.power().sum()
    for order in ORDERS:
        check(f"{order}_db", db(got[order] / dry), -3, 0.8)


def test_tone(pedal, noise, check):
    """Low-pass, 800 Hz to 12 kHz, against its design in six bands."""
    noise.play(60, 8000)
    open_power = noise.power()
    f = noise.freqs
    for knob in (0.0, 0.5):
        pedal.set("tone", knob)
        want = open_power * np.abs(one_pole(f, 800 * 15 ** knob) / one_pole(f, 12000)) ** 2
        check(f"{knob:g}_error_db", np.max(np.abs(band_errors(f, noise.power(), want))), 0, 0.5)


# ------------------------------------------------------- the other controls

def test_dry(pedal, bench, check):
    """With the mix fully down the effect sounds like bypass."""
    pedal.set("mix", 0.0)
    on = bench.tone()
    pedal.set("fx", "off")
    check("gain_db", on["gain_db"] - bench.tone()["gain_db"], -0.05, 0.05)
    check("thd_pct", on["thd"] * 100, *BYPASS_THD_PCT)


def test_echo_distortion(pedal, bench, check):
    """At normal playing level the tape's saturation is slight."""
    check("thd_pct", bench.tone(settle=1)["thd"] * 100, 0, 2.5)


@pytest.mark.parametrize("mix,dry,echo", [(0.25, 1, 0.5), (0.5, 1, 1), (0.75, 0.5, 1)])
def test_mix(pedal, bench, check, mix, dry, echo):
    """Up to noon the dry signal stays as in bypass and the echo comes up;
    from there the dry signal fades out. The dry signal's height is relative
    to bypass, the echo's to the one with the mix full up."""
    period = 0.8
    only_echo = envelope(bench.dev, period, periods=2)[0][0]
    pedal.set("fx", "off")
    bypass = envelope(bench.dev, period)[0][0]
    pedal.set("fx", "on")
    pedal.set("mix", mix)
    env, fs = envelope(bench.dev, period, periods=2)
    # The envelope starts at the louder one. The tape's low cut takes a little
    # off the echo, so at noon that is still the dry signal.
    if mix > 0.5:
        got = echo_at(env, fs, 1000 * period - 200, 0.03)[1], env[0]
    else:
        got = env[0], echo_at(env, fs, 200, 0.1)[1]
    check("dry", got[0] / bypass, dry - 0.03, dry + 0.03)
    check("echo", got[1] / only_echo, echo - 0.03, echo + 0.03)


@pytest.mark.parametrize("order", ["bloom", "reverb"])
def test_tight(pedal, noise, check, order):
    """High-pass into the tape and, in reverb, the plate: 20 to 800 Hz,
    against its design. The dry signal doesn't go through it."""
    pedal.set("order", order)
    if order == "reverb":
        pedal.set("space", 1.0)
    noise.play(60, 8000)
    full_bass = noise.power(settle=1.5)
    f = noise.freqs
    for knob in (0.5, 1.0):
        pedal.set("tight", knob)
        want = full_bass * np.abs((1 - one_pole(f, 20 * 40 ** knob)) / (1 - one_pole(f, 20))) ** 2
        err = band_errors(f, noise.power(settle=1.5), want)
        check(f"{knob:g}_error_db", np.max(np.abs(err)), 0, 0.7 if order == "bloom" else 3)
    pedal.set("mix", 0.0)
    dry = noise.power()
    pedal.set("fx", "off")
    check("dry_error_db", np.max(np.abs(band_errors(f, dry, noise.power()))), 0, 0.1)


def test_output_is_limited(pedal, bench, check):
    """A 1.3 V input with the mix at noon and a long decay after 40 ms, which
    adds up at 1 kHz: the limiter flattens the output at 1.5 V (1.53 at J3
    with the leads' +0.2 dB), so its rms can't pass that. The codec's filter
    overshoots sharp edges, so the peak can."""
    pedal.set("time", 0.0)
    pedal.set("decay", 0.8)
    pedal.set("mix", 0.5)
    r = bench.tone(amp=1.3, settle=3)
    check("peak_v", max(abs(r["pk_pos"]), abs(r["pk_neg"])), 1.2, 2.3)
    check("rms_v", r["rms_ac"], 0.9, 1.57)


# ----------------------------------------------------------- noise and load

@pytest.mark.parametrize("order", ORDERS)
def test_silence(pedal, bench, check, order):
    """Nothing builds up without input at a long decay, short of the runaway."""
    pedal.set("order", order)
    bench.dev.tone_off()
    pedal.set("fx", "off")
    time.sleep(1.5)
    pedal.set("fx", "on")
    pedal.set("space", 0.7)
    pedal.set("decay", 0.8)
    check("noise_mv", 1000 * bench.noise(settle=2)["rms"], 0, 0.8)


def test_cpu_load(pedal, check):
    """Everything runs all the time, whatever the order."""
    pedal.set("space", 1.0)
    time.sleep(2.1)  # a full averaging window
    check("load_pct", float(pedal.cpu()["load"].rstrip("%")), 0, 45)
