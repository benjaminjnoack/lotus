"""What lotus promises, checked on this computer without a pedal:

    .venv/bin/python -m pytest -q -s sim

The bench tests (tests/) check what can be measured at J3."""

import numpy as np
import pytest

from lotus_sim import FS, ORDERS, Pedal, ms_knob


def ms(t):
    return int(t * FS / 1000)


def click(p, seconds, volts=0.1, width_ms=2.0):
    """Response to a short burst of 100 Hz-4 kHz noise."""
    x = np.zeros(int(seconds * FS))
    n = ms(width_ms)
    x[:n] = volts * np.random.default_rng(1).uniform(-1, 1, n)
    return p.run(x)


def level_db(y):
    return 10 * np.log10(np.mean(y ** 2) + 1e-20)


def rt60(y, start):
    """From the slope of the energy decay curve (Schroeder), -5 to -30 dB."""
    e = np.cumsum(y[start:][::-1] ** 2)[::-1]
    d = 10 * np.log10(e / e[0] + 1e-20)
    a, b = np.argmax(d < -5), np.argmax(d < -30)
    return 60 / 25 * (b - a) / FS


def test_space_down_is_one_echo_for_all_orders():
    out = [click(Pedal(order=o, space=0.0, decay=0.6), 3) for o in ORDERS]
    assert np.max(np.abs(out[0])) > 0.01
    for y in out[1:]:
        assert np.max(np.abs(y - out[0])) < 1e-6


def test_reverb_is_at_once_only_in_reverb():
    level = {}
    for o in ORDERS:
        y = click(Pedal(order=o, space=1.0, time=ms_knob(300)), 1)
        level[o] = level_db(y[ms(20):ms(290)])
    print({k: round(v, 1) for k, v in level.items()})
    assert level["delay"] < -150 and level["bloom"] < -150 and level["reverb"] > -60


@pytest.mark.parametrize("time_ms", [200, 500])
def test_bloom_opens_on_the_beat(time_ms):
    """Each echo's energy is spread wider than the one before, about n T."""
    y = click(Pedal(order="bloom", space=0.6, decay=0.5, time=ms_knob(time_ms)), 4)
    t = np.arange(len(y)) / FS * 1000
    centre, width = [], []
    for n in (1, 2, 3):
        w = (t > (n - 0.5) * time_ms) & (t < (n + 0.5) * time_ms)
        e = y[w] ** 2 / np.sum(y[w] ** 2)
        centre.append(np.sum(e * t[w]) - n * time_ms)
        width.append(np.sqrt(np.sum(e * (t[w] - n * time_ms - centre[-1]) ** 2)))
    print(time_ms, "centre", np.round(centre, 1), "width", np.round(width, 1))
    assert width[0] < 5 and width[0] < 0.5 * width[1] and width[1] < width[2]
    assert np.max(np.abs(centre)) < 0.12 * time_ms


@pytest.mark.parametrize("order", ORDERS)
def test_decay_holds_whatever_the_time(order):
    got = {}
    for knob, want in ((0.45, 1.73), (0.7, 4.6)):
        for t in (40, 200, 500):
            y = click(Pedal(order=order, space=0.6, decay=knob, time=ms_knob(t)), 2.5 * want + 2)
            got[want, t] = rt60(y, ms(t))
    print(order, {k: round(v, 2) for k, v in got.items()})
    for (want, _), v in got.items():
        assert 0.6 * want < v < 1.4 * want


@pytest.mark.parametrize("order", ORDERS)
def test_runaway_is_bounded(order):
    """Loud noise into full decay, turning Time and Space, then silence."""
    p = Pedal(order=order, decay=1.0, level=1.0)
    rng = np.random.default_rng(2)
    peak = 0
    for i in range(12):
        p.set(time=rng.uniform(), space=rng.uniform())
        y = p.run(rng.uniform(-1, 1, 2 * FS) * (2.9 if i < 6 else 0))
        assert np.all(np.isfinite(y))
        peak = max(peak, np.max(np.abs(y)))
    p.set(level=0.25)
    quiet = np.max(np.abs(p.run(np.zeros(5 * FS))))
    print(order, "peak", round(peak, 3), "runaway at -12 dB", round(quiet, 3))
    assert peak <= 1.5 and quiet < 1.0


@pytest.mark.parametrize("order", ORDERS)
def test_bypass_empties(order):
    p = Pedal(order=order, decay=0.85, space=0.8, time=0.8)
    p.run(np.random.default_rng(3).uniform(-0.3, 0.3, 2 * FS))
    p.set(fx=False)
    p.run(np.zeros(3 * FS))
    p.set(fx=True)
    assert level_db(p.run(np.zeros(FS))) < -90


def test_orders_are_equally_loud():
    """Noise like a guitar's, everything at noon and at full Space."""
    x = np.random.default_rng(4).standard_normal(8 * FS)
    f = np.fft.rfftfreq(len(x), 1 / FS)
    spectrum = np.fft.rfft(x) * ((f > 100) & (f < 4000)) / np.sqrt(np.maximum(f, 1))
    x = np.fft.irfft(spectrum)
    x *= 0.05 / np.std(x)
    rows = {}
    for space in (0.0, 0.5, 1.0):
        for o in ORDERS:
            y = Pedal(order=o, space=space, decay=0.5).run(x)
            rows[space, o] = level_db(y[4 * FS:]) - level_db(x[4 * FS:])
    print({k: round(v, 1) for k, v in rows.items()})
    for space in (0.0, 0.5, 1.0):
        v = [rows[space, o] for o in ORDERS]
        assert max(v) - min(v) < 3


def test_changing_order_keeps_the_tail():
    for a in ORDERS:
        for b in ORDERS:
            p = Pedal(order=a, decay=0.7, space=0.7)
            p.run(np.random.default_rng(5).uniform(-0.2, 0.2, 2 * FS))
            p.set(order=b)
            y = p.run(np.zeros(FS // 2))
            assert level_db(y[ms(50):ms(300)]) > -50, (a, b)
