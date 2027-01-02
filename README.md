<p align="center"><img src="images/lotus.svg" alt="A smiling lotus in the middle of a pond in the rain, seen from straight above: rings from the raindrops spread and cross each other among lily pads, two small blue and red lotuses and a pair of koi" width="100%"></p>

# lotus

A mono guitar pedal of time and space for the Daisy
[Seed3](https://daisy.audio/products/seed3) in the
[Seed3 Pedal dev kit](https://daisy.audio/products/seed3-development-kit-pedal):
a tape echo and a plate reverb as one effect, put together in three ways by
SW1. The echo comes from
[perennial](https://github.com/benjaminjnoack/perennial), the plate from
[verb-garden](https://github.com/benjaminjnoack/verb-garden). Started from
flowerbox v0.1.0-4-gc345d7b on 2026-12-27.

| SW1 | Order | |
|---|---|---|
| Blue | **delay** | The space is far away. The note stays dry; its echoes come back reverberating |
| Green | **bloom** | Echo becomes space. The first echo is clear, and each repeat opens wider until they run together |
| Red | **reverb** | You are inside the space. The note reverberates at once, and all of that echoes |

## How it works

Reverberation is echoes, too many and too close together to tell apart. So
one set of knobs works on both: how long, how far away, and how much of it is
echo or space.

**Swapping a delay and a reverb changes almost nothing:** both are linear, so
either order gives the same sound, apart from the tape's saturation and
wobble. The orders here differ in what is heard. With c and s the cosine and
sine of Space:

| | Into the plate | Into the tape | Heard, before Tone and Mix |
|---|---|---|---|
| delay | tape | input | c · tape + s · plate |
| bloom | nothing | input | tape |
| reverb | input | c · input + s · plate | tape + s · plate |

In **bloom** the tape feeds back through six allpass filters in series, 40% of
the delay time long (150 ms at most). An allpass spreads sound in time without
making any frequency louder, so the loop doesn't howl. The filters' mean
delay is taken off the tape's, so the echoes stay on the beat.

Everything runs all the time and SW1 only moves the gains, in 20 ms, so
changing order keeps the echoes and the tail. **With Space fully down all
three orders are the same tape echo.** No modules from DaisySP's LGPL part.

## Controls

Every knob works on both the echo and the reverb, in every order.

| Control | Function |
|---------|----------|
| Knob 1 (VR1) | Tight: high-pass into echo and reverb, 20 Hz (full bass) to 800 Hz. The dry guitar keeps its bass. It acts on what you play next: what is already sounding, and a runaway, stay as they are |
| Knob 2 (VR2) | Time: how far away the walls are. The echo comes after 40 ms to 1 s, log scale, 200 ms at noon, and the plate or the bloom grows with it. Bends the pitch when turned |
| Knob 3 (VR3) | Decay: how long it all lasts, 0.3 s to 10 s (RT60), log scale; about a quarter longer in delay, whose echoes die away in the plate. Turning the time hardly changes it. **It runs away in the last tenth:** the echo feeds itself, even from the noise, and sounds until you turn VR3 down or switch the effect off |
| Knob 4 (VR4) | Space: from separate echoes (fully down) to reverberation (fully up) |
| Knob 5 (VR5) | Tone: low-pass on echo and reverb, 800 Hz (dark) to 12 kHz (bright) |
| Knob 6 (VR6) | Mix: the volume of echo and reverb. Fully down = dry. Up to noon the dry guitar stays as loud as in bypass while they come up; from noon on it fades out. Fully clockwise = echo and reverb only |
| Footswitch FSW1 | Each press switches the effect on or off. Bypass cuts everything and stops a runaway |
| Footswitch FSW2 | Tap tempo: two or more taps, 40 ms to 2 s apart, set the time. VR2 takes over again when turned |
| Toggle SW1 (3-position) | Order: delay (lever towards the USB-C ports) / bloom (centre) / reverb (away from them) |
| Toggle SW3 | Moving it switches the effect on (lever away from the USB-C ports) or to bypass (towards them), whatever FSW1 did before. Its position decides at power-up |
| Toggle SW2 | Local (lever away from the USB-C ports) / remote (towards them) |
| LED1 (red) | Lit while the effect is on |
| LED2 (RGB) | Order: blue delay, green bloom, red reverb. It dips once per delay time, if that is 100 ms or more |
| Seed3 user LED (on the module) | Remote-control traffic |

The knobs are in the order of the signal chain, as on perennial. There is no
level knob: the dry guitar is as loud as in bypass up to noon on the mix, and
the mix sets the volume of echo and reverb. The output is clean up to 1.0 V
peak and limited to 1.5 V.

Connections: guitar into IN LEFT (J2); OUT LEFT (J3) and OUT RIGHT (J5)
carry the same signal. 9 V centre-negative supply on the barrel jack.
Seed3's own USB-C only to install the bootloader.

**Where to put it:** not in the loop of a noise suppressor such as the BOSS
NS-2. The gate mutes the pedal's output while the tail goes on inside it, so
it comes back when the gate opens for the next note (heard on verb-garden).

**Spread block processing:** the delay lines are in the SDRAM, and working on
it in one burst per audio block, 1000 times a second, can put a 1 kHz tone
into an amp's FX loop, even in bypass. So this pedal uses flowerbox's spread
block processing (`SpreadWork()` in `effect.cpp`): the same work in 48 slices,
evenly over each block, for 1 ms more delay from input to output. The tone was
found on verb-garden; this pedal has had the fix from the start. How it was
found and fixed:
[flowerbox/docs/fx-loop-tone.md](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/fx-loop-tone.md).

Keep the amp off while powering, restarting or flashing the pedal
([flowerbox/docs/pedal-kit.md](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/pedal-kit.md)).

## Remote control

Over USB serial on the kit's J7, SW2 on remote
([flowerbox/docs/remote-control.md](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/remote-control.md)).

| Command | Effect |
|---------|--------|
| `id`, `mode`, `get`, `stream <hz>`, `cpu`, `help` | As in flowerbox |
| `set <knob> <0..1>` | `tight`, `time`, `decay`, `space`, `tone` or `mix` |
| `set fx on\|off` | Effect on / bypass (FSW1's and SW3's job in local mode) |
| `set order delay\|bloom\|reverb` | Order (SW1's job in local mode) |
| `set tap a\|b` | Each change is one tap (FSW2's job in local mode). After tapping, `time` counts again once it moves by more than 0.02 |

```sh
.venv/bin/python flowerbox/tools/bench/pedal_remote.py get
```

## On the computer

`sim/` runs the pedal's own `effect.cpp` without a pedal (needs `g++`):

```sh
.venv/bin/python -m pytest -q sim    # what the README promises, about 7 s
.venv/bin/python sim/render.py       # a plucked phrase, as WAVs in build/renders/
```

## Download

The latest version, ready to flash:
**[lotus releases](https://github.com/benjaminjnoack/lotus/releases/latest)** (the file ending in
`-seed3-pedal.bin`). No toolchain needed.

The easiest way to flash it is from its page in the
[Daisy Community Garden](https://bell.daisy.audio/garden), in Chrome or Edge:
it installs the bootloader too, if needed. By hand:

1. **Disconnect or switch off the amp:** flashing and restarting can send
   loud bursts to the output.
2. The Seed3 needs the Daisy Bootloader v6.4 in its "external" version, which
   takes programs over the kit's own USB-C port (J7). If yours is missing:
   [Install it once](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/flashing.md#install-it-once).
3. Connect J7 to the computer. Press and release RESET, then tap BOOT while
   the Seed3's USER LED pulses.
4. With [dfu-util](https://dfu-util.sourceforge.net/):

```sh
dfu-util -a 0 -s 0x90040000:leave -d ,0483:df11 -D lotus-v2.0.0-seed3-pedal.bin
```

"File downloaded successfully" is what counts; an error after it is normal.
`id` over the remote control reports the version. What changed in each one:
[CHANGELOG.md](CHANGELOG.md).

## Build and flash

```sh
git clone --recurse-submodules https://github.com/benjaminjnoack/lotus.git   # or, in a clone:
flowerbox/tools/setup.sh   # once: submodules, libDaisy + DaisySP, bench venv
make
make flash                 # over J7, no buttons
make test                  # the same, then the bench tests
```

The pedal runs from SRAM under the Daisy Bootloader. If `make flash` can't
reach it (another firmware, or a crash), press and release RESET, tap BOOT
while the Seed3's USER LED pulses, and run it again. `make test` needs the
bench setup in [flowerbox/docs/testing.md](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/testing.md).

See [flowerbox/docs/flashing.md](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/flashing.md). To move to a
newer flowerbox: `flowerbox/tools/update.sh`.

## Layout

| Path | What |
|------|------|
| `effect.cpp` | Knob names, the `order` and `tap` settings, tap tempo, how the parts are put together, LED2 in `UpdateUi` |
| `tape.cpp`, `tape.h` | The tape echo, with its loop open |
| `plate.cpp`, `plate.h` | Dattorro's plate, with a size |
| `diffuser.cpp`, `diffuser.h` | The allpasses in bloom's loop |
| `dsp.h` | Delay line, allpass, filter and sine they use |
| `sim/` | The effect on the computer: checks and listening examples |
| `Makefile` | `TARGET`, the extra sources; includes `flowerbox/pedal.mk` |
| `flowerbox/` | flowerbox, pinned |
| `tests/` | Bench tests, run by `make test` |
| `CHANGELOG.md`, `STATUS.md` | What changed in each version; the dated log of what was tried on hardware |
| `bench/` | This pedal's captures and `MANIFEST.md` |
| `images/` | The README banner, `lotus.svg`, and a 640×360 crop of it, `lotus-640x360.png` |
| `garden/` | The texts for the Daisy Community Garden |

## Possible enhancements

- **More wobble** (wow, flutter and drift). It is fixed at 30% of perennial's
  full depth (`kWobble` in `tape.cpp`), a cautious choice, not a technical
  limit. It adds up with every repeat, so short times with a long decay can
  take the least, and it reaches the reverb in bloom and reverb. Two ways to
  offer more, neither tried:
  - **With Time (VR2), on a curve:** as now up to about noon, then rising to
    perennial's full depth at 1 s. Long times repeat less often, and more
    distant echoes would come back less steady. But a long, steady echo or a
    short, wobbly one would not be possible.
  - **On a button:** SW4 or SW5, both free, stepping through low, medium
    and full at any time setting.

## Status

What was tried on hardware and what happened, dated: [STATUS.md](STATUS.md).

## License

MIT: [LICENSE](LICENSE). [flowerbox](https://github.com/benjaminjnoack/flowerbox/blob/main/LICENSE) is MIT too. The
libraries it brings keep their own licenses: libDaisy and DaisySP are MIT,
and libDaisy includes ST and Arm code under their own terms.
