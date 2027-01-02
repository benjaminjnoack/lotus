# lotus status

The dated log of what was tried on hardware, oldest first: the firmware
commit, what was tried and what happened, with links to the captures in
[bench/](bench/MANIFEST.md).

- 2026-12-27: started from flowerbox v0.1.0-4-gc345d7b (passthrough).
- 2026-12-27 12:23, a527461 (the untouched passthrough), flashed over J7 in
  place of perennial 1.0.0, standard setup, no amp. `make test`: 22 passed;
  gain +0.20 dB, THD 0.07%, noise 0.21 mV rms
  ([results](bench/2026-12-27-1223-test-results.csv), [manifest](bench/MANIFEST.md)).
- 2026-12-27 12:26-12:55: **the echo, plate and bloom on the bench**, flashed
  over J7, standard setup, no amp. 6d200fc first, then 3202619, then 0d22b9e.
  - `make test` on 0d22b9e: 52 passed
    ([results](bench/2026-12-27-1243-test-results.csv)), and again in a repeat
    (not saved). Load 38%, no late blocks. With Space down the orders' echoes
    are the same within a few percent. Between the note and its first echo,
    300 ms, reverb is at -21 dB and the other two at -60. Bloom's echoes at
    300 ms are 3, 38 and 72 ms wide (rms) and on the beat within 6 ms.
    RT60 for 2.1 s asked: delay 2.5 to 2.7, bloom 2.1 to 2.2, reverb 2.1 to 2.2,
    at 60 and 300 ms.
  - **The delay order was too loud at first:** 1.19 V in a runaway with the
    level at noon (6d200fc), 0.95 V with a shorter plate decay there
    (3202619, [results](bench/2026-12-27-1235-test-results.csv)). The plate
    now saturates like the tape (0d22b9e).
  - **Peak output at J3**, 0d22b9e, tone full up, 1 kHz (script not kept):

    | State | delay | bloom | reverb |
    |---|---|---|---|
    | Bypass, 150 mV in | 0.155 V | | |
    | All at noon, 150 mV in | 0.33 | 0.22 | 0.23 |
    | Level noon, mix and space full, decay 0.9, 40 ms, 150 mV in | 0.67 | 0.51 | 0.53 |
    | The same, decay full | 0.60 | 0.64 | 0.59 |
    | Runaway, no input, level noon, mix full: worst of six settings | 0.66 | 0.52 | 0.50 |
    | Runaway, no input, level full | 1.53 | 1.50 | 1.40 |
    | All full, 150 mV in | 1.60 | 1.57 | 1.64 |

  - **The tests can fail:** a build with nine deliberate errors failed 21 of
    52 (not committed).
  - Clicks: none in the simulator when changing order, switching off, or
    turning Space, Time and Decay under a 220 Hz tone (script not kept).
  Not checked: a guitar, an amp, how it sounds, the controls by hand, FSW1,
  SW1's direction, the LEDs, a cold start, the 1 kHz tone in an FX loop.
- 2026-12-27 12:56, d89646c (0d22b9e's effect), 1 kHz 150 mV at J3, standard
  setup, no amp, tone full up:
  [bypass](bench/2026-12-27-1256-j3-bypass-1khz-150mv.png) 0.154 V peak,
  [delay, all at noon](bench/2026-12-27-1256-j3-delay-noon-1khz-150mv.png) 0.26,
  [delay in a runaway, level at noon](bench/2026-12-27-1256-j3-delay-runaway-level-noon-1khz-150mv.png) 0.67,
  [reverb, everything full](bench/2026-12-27-1256-j3-reverb-all-full-1khz-150mv.png) 1.60
  ([manifest](bench/MANIFEST.md)). Left on the board: d89646c, bypassed.
- 2026-12-27, by 13:49, user: **played for over half an hour in the amp's FX loop:
  "Flawless performance."** More notes may come with time. Build not stated;
  last flashed was d89646c. No tone or clicks were reported, but neither was
  mentioned by name. Powered as always in the guitar rig
  (`flowerbox/docs/bench.md`, "Guitar rig"). Orders, settings and amp settings
  not recorded. The user asked whether the wobble could be increased: README,
  "Possible enhancements".
- 2026-12-27 13:52: **moved to flowerbox v0.1.0**, flashed over J7 (0d37d69).
  The effect is d89646c's, unchanged, and flowerbox differs only in documents
  and `tools/update.sh`. Standard setup, no amp. `make test`: 52 passed, load
  38.1%, no late blocks ([results](bench/2026-12-27-1355-test-results.csv),
  [manifest](bench/MANIFEST.md)). Not played on this build.
- 2026-12-27, by 14:02: **1.0.0 released** (flowerbox v0.1.0). The `.bin` from
  GitHub, flashed over J7: `id` reports `v1.0.0`, 52 passed
  (`make release-check`, results not saved). Standard setup, no amp. Not
  played; the effect is the one played earlier today. Left on the board.
- 2026-12-27, by 14:28: **1.0.0 flashed from the Community Garden** (user; browser
  and whether the bootloader was installed again not stated). `id`: `v1.0.0`,
  the release's build time. Standard setup, no amp. `make test-only ANY=1`: 51
  passed, 1 skipped (the start-up test), load 37.9%, no late blocks
  ([results](bench/2026-12-27-1428-test-results.csv),
  [manifest](bench/MANIFEST.md)). `ANY=1` because the checkout has the banner,
  which the release hasn't; no firmware file differs. Not played on this
  build. Left on the board: 1.0.0.
- 2026-12-30 13:44-14:01: **FSW1 switches the effect; tap tempo is on FSW2**
  (3545a52, flowerbox v0.1.0-10-gb1b6267, flashed over J7). Standard setup, no amp.
  `make test`: 52 passed, load 38.4%, no late blocks; results not saved. By hand in
  local mode (user, by 14:01): LED2's dips follow taps on FSW2 without LED1
  changing, and FSW1 switches LED1 without changing the dips. Not checked:
  stopping a runaway with FSW1, a guitar, an amp, how switching sounds.
- 2026-12-31 14:04-14:13: **new BNC-to-TS bench cables checked** on v2.0.0,
  already on the board. Standard setup but for those leads, J7 connected, no
  amp. `make test-only`: 51 passed, 1 skipped (the start-up test), load 38.7%,
  no late blocks ([results](bench/2026-12-31-1407-test-results-bnc-ts.csv)). Bypass
  measures as with the old leads
  ([tone](bench/2026-12-31-1409-j3-bypass-1khz-150mv-bnc-ts.png),
  [no input](bench/2026-12-31-1409-j3-bypass-no-input-bnc-ts.png),
  [response against the old leads](bench/2026-12-31-1408-j3-bypass-response-bnc-ts-vs-old-leads.csv)),
  and flexing the cables caused no dropouts
  ([60 s](bench/2026-12-31-1411-j3-bypass-1khz-150mv-bnc-ts-wiggle.png),
  [manifest](bench/MANIFEST.md)). More in flowerbox's `STATUS.md`. Left on the
  board: v2.0.0.
- 2026-12-31 19:36, released 19:47: **2.0.0 released**. The `.bin` GitHub Actions
  built, downloaded (checksums OK) and flashed over J7 (`make release-check`):
  `id` reports `v2.0.0`, 52 passed, load 38.5%; results not
  saved. Standard setup, no amp. Not checked: a guitar, an amp, the controls by
  hand, flashing it from the Community Garden. Left on the board: this, bypassed.
- 2027-01-01 19:24-19:34: **knobs in signal-chain order, tight instead of level,
  and the mix as the volume of echo and reverb**, as on perennial 3.0.0
  (7af4f81, flashed over J7; 6ce9f72 has the same firmware source). Standard
  setup, no amp.
  - `make test` on 6ce9f72: 54 passed, load 38.2%, no late blocks
    ([results](bench/2027-01-01-1932-test-results.csv), [manifest](bench/MANIFEST.md)).
  - Mix at 0.25, 0.5 and 0.75: dry 1.00, 1.00, 0.50 of bypass; echo 0.50, 1.00,
    1.00 of what it is fully up. Tight within 0.3 dB of its design in bloom,
    0.45 in reverb; not measured in delay. The dry signal doesn't change.
  - **Peak output at J3**, 7af4f81, mix at noon, tight down, tone full up, 1 kHz.
    Echoes and dry signal add up or cancel depending on the frequency, so the
    worst case may be higher:

    | State | delay | bloom | reverb |
    |---|---|---|---|
    | [Bypass](bench/2027-01-01-1926-j3-bypass-150mv.png), 150 mV in | 0.155 V | | |
    | All at noon, 150 mV in | [0.17](bench/2027-01-01-1926-j3-delay-noon-150mv.png) | [0.21](bench/2027-01-01-1926-j3-bloom-noon-150mv.png) | [0.25](bench/2027-01-01-1926-j3-reverb-noon-150mv.png) |
    | Decay 0.9, space full, 40 ms, 150 mV in | [0.69](bench/2027-01-01-1926-j3-delay-loudest-150mv.png) | [0.41](bench/2027-01-01-1926-j3-bloom-loudest-150mv.png) | [0.38](bench/2027-01-01-1927-j3-reverb-loudest-150mv.png) |
    | Runaway, no input, space at noon, 40 ms | [0.36](bench/2027-01-01-1926-j3-delay-runaway-no-input.png) | [0.37](bench/2027-01-01-1926-j3-bloom-runaway-no-input.png) | [0.48](bench/2027-01-01-1927-j3-reverb-runaway-no-input.png) |
    | Runaway started by a 700 Hz tone, mix full up (`test_runaway`) | 0.69 | 0.41 | 0.48 |

  - **Noise without input**, time and space at noon, mV rms
    ([results](bench/2027-01-01-1933-noise-no-input.csv)): bypass 0.21, mix down
    0.21. Mix at noon: 0.24 to 0.25 with the decay at noon, 0.27 to 0.29 at 0.8.
    Mix full up, decay 0.8: 0.22 to 0.24. At noon the input's hiss is heard
    dry and wet, as on perennial, where the user accepted it.
  - **The tests can fail:** a build with the old equal-power mix, tight only to
    600 Hz and the limiter at 2.2 V failed all six new tests (not committed).
  Not checked: a guitar, an amp, the controls by hand, clicks when turning
  tight or mix. Left on the board: 6ce9f72, effect off.
- 2027-01-01, by 20:08, user: 3.0.0's firmware source (last flashed: 6ce9f72)
  "sounds good". Where it was played, settings and amp settings not stated.
- 2027-01-01, released 20:15: **3.0.0 released** (flowerbox v0.2.0). The `.bin` GitHub
  Actions built, downloaded (checksums OK) and flashed over J7 (`make
  release-check`): `id` reports `v3.0.0`, 54 passed, load 38.1%, no late blocks;
  results not saved. Standard setup, no amp. Not checked: this `.bin` with a
  guitar or an amp, flashing it from the Community Garden. Left on the board:
  3.0.0.
