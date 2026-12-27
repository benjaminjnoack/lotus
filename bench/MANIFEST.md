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
