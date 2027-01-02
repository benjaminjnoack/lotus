# Changelog

What changed in each version, newest first, in the format of
[Keep a Changelog](https://keepachangelog.com/). Each section becomes that
version's release notes: write it for people who play the pedal
([flowerbox/docs/releasing.md](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/releasing.md)).

## [3.0.0] - 2027-01-01

### Changed

- **The knobs are in the order of the signal chain**, 1 to 6: tight, time,
  decay, space, tone, mix. Only decay and space are where they were. Set them
  all before you play: where the tone was is now the mix.
- **Mix is now the volume of echo and reverb.** Up to noon the dry guitar
  stays as loud as in bypass; from there it fades out, to echo and reverb
  only. Before, it got quieter as soon as the mix went up. At noon,
  everything is 3 dB louder than before with the level at noon.

### Added

- **Tight** on knob 1: cuts the bass going into echo and reverb, not the dry
  guitar's.

### Removed

- **The level knob.** Everything is at the volume it had with the level at
  noon, apart from the mix. Knob 1 no longer silences the pedal or boosts it.

## [2.0.0] - 2026-12-30

### Changed

- **Footswitch FSW1 switches the effect on and off**, as well as SW3. Moving
  SW3 sets it to the lever's position, which also decides at power-up.
- **Tap tempo moved from FSW1 to FSW2.**

## [1.0.0] - 2026-12-27

The first numbered version: a mono guitar pedal of time and space, a tape echo
and a plate reverb in one.

- **Three orders** on SW1: delay (echoes that reverberate), bloom (echoes that
  open into reverberation) and reverb (reverberation that echoes). Changing
  order keeps the tail.
- **Every knob works on both:** decay (0.3 to 10 s, then runaway in the last
  tenth: turn the level down before trying it), space, time (40 ms to 1 s, or
  up to 2 s by tapping FSW1) and tone, with mix and level.
- Every control can also be set over USB.
