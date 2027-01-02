# lotus

lotus is a mono guitar pedal of time and space for the Daisy Seed3 in the Seed3 Pedal dev kit. It is a tape echo and a plate reverb as one effect, and a three-way toggle puts them together as **delay**, **bloom** or **reverb**.

Reverberation is made of echoes, too many and too close together to tell apart. So lotus doesn't have one set of knobs for the echo and another for the reverb: every knob works on both.

## The three orders

- **Delay** (blue): the space is far away. The note stays dry, and its echoes come back reverberating.
- **Bloom** (green): echo becomes space. The first echo is clear, and each repeat opens wider until they run together into reverberation, still centred on the beat.
- **Reverb** (red): you are inside the space. The note reverberates at once, and all of that echoes.

With the space knob fully down, all three are the same tape echo. Turning it up opens that echo in three different ways. Everything runs all the time and the toggle crossfades over 20 ms, so you can change order while a tail is ringing and it carries on.

## How it works

- **The echo** is the tape type from [perennial](https://github.com/benjaminjnoack/perennial): soft, slightly asymmetric saturation, a little less treble and bass on each repeat, and a small fixed amount of wow, flutter and drift.
- **The plate** is Jon Dattorro's, from "Effect Design, Part 1" (JAES, 1997), as in [verb-garden](https://github.com/benjaminjnoack/verb-garden), but its size follows the time knob.
- **Bloom** doesn't use the plate. It puts six allpass filters inside the tape's feedback loop. They spread the sound in time without making any frequency louder, so each pass is wider than the last and the loop doesn't howl.

Simply swapping a delay and a reverb changes almost nothing, because either order gives nearly the same sound. That is why the orders here differ in what you hear, and not only in which effect comes first.

Before all that comes tight, and after it tone → mix with dry → limiter. The knobs are in the same order.

## Controls

| Control | What it does |
|---------|--------------|
| Knob 1 | Tight: cuts the bass going into echo and reverb, from 20 Hz (full bass) to 800 Hz. The dry guitar keeps its bass |
| Knob 2 | Time: how far away the walls are. Echoes 40 ms to 1 s apart, 200 ms at noon, in a space that grows with them. Turning it bends the pitch slowly, like a motor changing speed |
| Knob 3 | Decay: how long it all lasts, 0.3 to 10 s. Changing the time hardly changes it |
| Knob 4 | Space: from separate echoes (fully down) to reverberation (fully up) |
| Knob 5 | Tone: low-pass on echo and reverb, 800 Hz (dark) to 12 kHz (bright) |
| Knob 6 | Mix: the volume of echo and reverb. Up to noon the dry guitar stays at full volume; from there it fades out, to echo and reverb only fully up |
| Footswitch 1 | Each press switches the effect on or off |
| Footswitch 2 | Tap tempo: tap twice or more to set the time, up to 2 s. Turning knob 2 takes over again |
| SW1 | Order: delay (lever towards the USB-C ports), bloom (centre), reverb (away from them) |
| SW2 | Local control (lever away from the USB-C ports) or remote control over USB (towards them) |
| SW3 | Moving it switches the effect on (lever away from the USB-C ports) or to bypass (towards them). Its position decides at power-up |
| LED1 | Lit while the effect is on |
| LED2 | Order: blue for delay, green for bloom, red for reverb. It dips once per delay time, from 100 ms up |

**It runs away in the last tenth of the decay knob, in every order.** The echoes feed themselves, even with nothing plugged in, and keep sounding until you turn the knob down or switch the effect off. With the mix at noon or above that settles at about three to five times normal playing level, so turn the mix down before you try it.

The limiter leaves the output alone up to 1 V peak and holds it to about 1.5 V. Bypass cuts the echoes and the reverb.

**Keep the amp off while powering, restarting or flashing the pedal:** flashing daisy-driver, which shares this pedal's base, was measured to send short bursts near full scale to the output, and powering up may do the same.

## Connections

- Guitar into IN LEFT. OUT LEFT and OUT RIGHT carry the same mono signal.
- 9 V centre-negative supply on the barrel jack.
- It belongs in the amp's FX loop, which is where it has been played.
- **Don't put it in the loop of a noise suppressor** such as the BOSS NS-2. The gate mutes the output while the tail goes on inside the pedal, so old sound can come back with the next note. This was heard with verb-garden, on the same base. Put lotus after the suppressor.

## Flash it

The firmware here is ready to flash, with no toolchain needed. **Disconnect the amp first.**

**In Chrome or Edge:** use this page's flash button and follow its steps. They have been tried on the pedal kit. There are two USB ports:

1. **The Seed3's own USB-C**, only to install the bootloader: the Daisy Bootloader v6.4 for external USB pins. If your Daisy already has that one, skip this.
2. **The kit's own USB-C (J7)**, to flash the pedal. Tap RESET, then tap BOOT while the Seed3's USER LED pulses.

**With [dfu-util](https://dfu-util.sourceforge.net/):** with that bootloader installed, connect J7, tap RESET, then tap BOOT while the USER LED pulses, and run:

```sh
dfu-util -a 0 -s 0x90040000:leave -d ,0483:df11 -D lotus-v3.0.0-seed3-pedal.bin
```

An error after "File downloaded successfully" is normal.

Unplug the Seed3's own USB-C before playing. Every version, with checksums and licences, is on [GitHub](https://github.com/benjaminjnoack/lotus/releases).

## Build it yourself

The source is at [github.com/benjaminjnoack/lotus](https://github.com/benjaminjnoack/lotus).

```sh
git clone --recurse-submodules https://github.com/benjaminjnoack/lotus.git
cd lotus
flowerbox/tools/setup.sh   # once: libraries and Python tools
make
```

The default build runs from SRAM under the Daisy Bootloader. If a flowerbox-based pedal is already running on the kit, connect J7 and run `make flash`, which flashes over the kit's own USB port (J7) without any button presses.

If the pedal can't be reached that way, press and release RESET, tap BOOT while the Seed3's USER LED pulses, and run `make flash` again. This needs the Daisy Bootloader on the Seed3; `flowerbox/docs/flashing.md` in the repository has the details.

## Remote control

With SW2 on remote, every knob and setting can be driven over USB serial, which is handy for testing or for saving a sound as a script:

```text
set order bloom
set time 0.6
set space 0.7
```

## Measured on the pedal

- Echoes arrive within 1 ms of the set time at 40 ms, 200 ms and 1 s.
- In the 300 ms between a note and its first echo, the reverb order is already sounding, 21 dB below the note. The other two are silent, about 60 dB below it.
- In bloom at 300 ms, the first three echoes are about 3, 38 and 73 ms wide (rms), and stay within 6 ms of the beat.
- The three orders are matched in loudness to within about 2 dB.
- With no input and decay at 80%, the output noise is 0.22 to 0.26 mV RMS, against 0.21 mV in bypass.
- CPU load is about 38%, in any order.

The repository includes the bench tests behind these numbers and a dated log of what was tried on hardware. It can also run the effect on a computer and write sound examples, without a pedal.

## Built on flowerbox

lotus is built on [flowerbox](https://github.com/benjaminjnoack/flowerbox), a shared base for Seed3 pedal programs that handles the hardware, audio and remote control. The effect itself is a few small C++ files. Its echo comes from perennial and its plate from verb-garden, both pedals on the same base, and its LED colours follow [daisy-driver](https://github.com/benjaminjnoack/daisy-driver), an overdrive.

## License

MIT. libDaisy and DaisySP keep their own licenses.
