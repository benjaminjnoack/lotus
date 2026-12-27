# Bench captures

Screenshots and instrument files from measurements of this pedal, one row
per file. Every capture is committed here with its row; see the policy in
[flowerbox/CLAUDE.md](../flowerbox/CLAUDE.md#bench-captures) and
[flowerbox/docs/bench.md](../flowerbox/docs/bench.md).

**File names:** `YYYY-MM-DD-HHMM-<what>-<condition>.<ext>`, using the time
the instrument shows on the capture (or the file time when there is none),
e.g. `2026-12-13-0920-j3-bypass-1khz-150mv-docked.png`.

**Each row says:** the firmware commit; the instrument and its settings;
what is connected where (probe tips and grounds, jumpers, ×1/×10); the
kit's and the laptop's power and USB state; the signal applied; what the
capture shows; and the user's or our reading of it, saying which. Mark
anything not recorded at the time as such.

`flowerbox/tools/bench/scope.py` appends its rows under "Script captures
(scope.py)" below. Add a hand-written section (date, common setup, then a
table) for screenshots and other instrument files.

## Script captures (scope.py)

Rows appended by the script. "Setup" refers to the standard setup in
docs/bench.md unless it says otherwise; the
firmware column is the repo HEAD at capture time, not a check of what
was flashed, unless it says "reported over J7". Add knob positions
and readings to "Note".

| File | Firmware | Mode / signal | Capture | Results | Setup | Note |
|------|----------|---------------|---------|---------|-------|------|
| `2026-12-27-1223-test-results.csv` | flashed: lotus a527461 built Dec 27 2026 12:22:59 app=sram flowerbox=v0.1.0-4-gc345d7b (reported over J7) | make test (docs/testing.md) | measured values and limits, no waveforms | 22 passed | standard (docs/bench.md) | Pedal state and cpu read after the run, with the controls put back. Pedal state t=11381 mode=remote fx=off vr1=0.544 vr2=0.295 vr3=0.359 vr4=0.939 vr5=0.019 vr6=0.731 \| phys fx=off knobs=0.544,0.296,0.359,0.939,0.019,0.731 cpu block=2244 avg=2241 max=2429 fx=979 period=479812 load=0.467% peak=0.506% |
| `2026-12-27-1235-test-results.csv` | flashed: lotus 3202619 built Dec 27 2026 12:31:23 app=sram flowerbox=v0.1.0-4-gc345d7b (reported over J7) | make test (docs/testing.md) | measured values and limits, no waveforms | 52 passed | standard (docs/bench.md) | Pedal state and cpu read after the run, with the controls put back. Pedal state t=229339 mode=remote fx=off order=reverb tap=a level=0.544 mix=0.295 decay=0.359 space=0.939 time=0.019 tone=0.730 \| phys fx=off order=reverb tap=a knobs=0.544,0.296,0.359,0.939,0.019,0.731 cpu block=189890 avg=179031 max=222264 fx=177223 period=479781 load=37.315% peak=46.326% late=0 |
| `2026-12-27-1243-test-results.csv` | flashed: lotus 0d22b9e built Dec 27 2026 12:40:06 app=sram flowerbox=v0.1.0-4-gc345d7b (reported over J7) | make test (docs/testing.md) | measured values and limits, no waveforms | 52 passed | standard (docs/bench.md) | Pedal state and cpu read after the run, with the controls put back. Pedal state t=229204 mode=remote fx=off order=reverb tap=a level=0.544 mix=0.296 decay=0.359 space=0.939 time=0.019 tone=0.730 \| phys fx=off order=reverb tap=a knobs=0.544,0.295,0.359,0.938,0.019,0.731 cpu block=195553 avg=182823 max=229946 fx=180997 period=479900 load=38.096% peak=47.915% late=0 |
| `2026-12-27-1256-j3-bypass-1khz-150mv.csv`<br>`2026-12-27-1256-j3-bypass-1khz-150mv.png` | flashed: lotus d89646c built Dec 27 2026 12:56:13 app=sram flowerbox=v0.1.0-4-gc345d7b (reported over J7) | capture; W1 sine 1001.0 Hz 150 mV pk | 8192 samples at 100000 Hz, range 5 V, DC, avg filter | DC -0.4 mV, pk +154/-154 mV, gain +0.20 dB, THD 0.08%, H2 -72 H3 -68 H4 -76 dBc | standard (docs/bench.md) | bypass Pedal state t=4768 mode=remote fx=off order=reverb tap=a level=0.544 mix=0.295 decay=0.359 space=0.938 time=0.019 tone=0.730 \| phys fx=off order=reverb tap=a knobs=0.544,0.295,0.359,0.939,0.019,0.731 cpu block=203630 avg=186633 max=213589 fx=184812 period=479672 load=38.908% peak=44.528% late=0 |
| `2026-12-27-1256-j3-delay-noon-1khz-150mv.csv`<br>`2026-12-27-1256-j3-delay-noon-1khz-150mv.png` | flashed: lotus d89646c built Dec 27 2026 12:56:13 app=sram flowerbox=v0.1.0-4-gc345d7b (reported over J7) | capture; W1 sine 1001.0 Hz 150 mV pk | 8192 samples at 100000 Hz, range 5 V, DC, avg filter | DC -0.9 mV, pk +252/-256 mV, gain +2.48 dB, THD 0.99%, H2 -40 H3 -54 H4 -74 dBc | standard (docs/bench.md) | delay, all at noon, tone full Pedal state t=12256 mode=remote fx=on order=delay tap=a level=0.500 mix=0.500 decay=0.500 space=0.500 time=0.500 tone=1.000 \| phys fx=off order=reverb tap=a knobs=0.544,0.295,0.359,0.938,0.019,0.731 cpu block=188388 avg=183343 max=213589 fx=181523 period=479770 load=38.215% peak=44.519% late=0 |
| `2026-12-27-1256-j3-delay-runaway-level-noon-1khz-150mv.csv`<br>`2026-12-27-1256-j3-delay-runaway-level-noon-1khz-150mv.png` | flashed: lotus d89646c built Dec 27 2026 12:56:13 app=sram flowerbox=v0.1.0-4-gc345d7b (reported over J7) | capture; W1 sine 1001.0 Hz 150 mV pk | 8192 samples at 100000 Hz, range 5 V, DC, avg filter | DC +0.4 mV, pk +668/-542 mV, gain +11.06 dB, THD 24.07%, H2 -13 H3 -32 H4 -23 dBc | standard (docs/bench.md) | delay, level noon, runaway Pedal state t=20500 mode=remote fx=on order=delay tap=a level=0.500 mix=1.000 decay=1.000 space=0.500 time=0.000 tone=1.000 \| phys fx=off order=reverb tap=a knobs=0.544,0.295,0.359,0.938,0.019,0.730 cpu block=191973 avg=186479 max=223096 fx=184658 period=479828 load=38.864% peak=46.495% late=0 |
| `2026-12-27-1256-j3-reverb-all-full-1khz-150mv.csv`<br>`2026-12-27-1256-j3-reverb-all-full-1khz-150mv.png` | flashed: lotus d89646c built Dec 27 2026 12:56:13 app=sram flowerbox=v0.1.0-4-gc345d7b (reported over J7) | capture; W1 sine 1001.0 Hz 150 mV pk | 8192 samples at 100000 Hz, range 5 V, DC, avg filter | DC -5.9 mV, pk +1600/-1352 mV, gain +19.06 dB, THD 31.59%, H2 -11 H3 -23 H4 -23 dBc | standard (docs/bench.md) | reverb, everything full, 40 ms Pedal state t=28728 mode=remote fx=on order=reverb tap=a level=1.000 mix=1.000 decay=1.000 space=1.000 time=0.000 tone=1.000 \| phys fx=off order=reverb tap=a knobs=0.544,0.295,0.359,0.938,0.018,0.730 cpu block=195815 avg=189114 max=223096 fx=187295 period=479714 load=39.422% peak=46.506% late=0 |
| `2026-12-27-1355-test-results.csv` | flashed: lotus 0d37d69 built Dec 27 2026 13:52:04 app=sram flowerbox=v0.1.0 (reported over J7) | make test (docs/testing.md) | measured values and limits, no waveforms | 52 passed | standard (docs/bench.md) | Pedal state and cpu read after the run, with the controls put back. Pedal state t=229312 mode=remote fx=on order=bloom tap=a level=0.481 mix=0.728 decay=0.759 space=0.258 time=0.468 tone=0.696 \| phys fx=on order=bloom tap=a knobs=0.482,0.728,0.759,0.258,0.468,0.696 cpu block=195199 avg=182791 max=224621 fx=180966 period=479828 load=38.095% peak=46.813% late=0 |
| `2026-12-27-1428-test-results.csv` | flashed: lotus v1.0.0 built Dec 27 2026 18:58:08 app=sram flowerbox=v0.1.0 (reported over J7) | make test (docs/testing.md) | measured values and limits, no waveforms | 51 passed, 1 skipped | standard (docs/bench.md) | Pedal state and cpu read after the run, with the controls put back. Pedal state t=254507 mode=remote fx=on order=bloom tap=a level=0.481 mix=0.728 decay=0.759 space=0.258 time=0.468 tone=0.696 \| phys fx=on order=bloom tap=a knobs=0.481,0.728,0.759,0.258,0.468,0.696 cpu block=191444 avg=181917 max=216084 fx=180091 period=479660 load=37.926% peak=45.049% late=0 |
