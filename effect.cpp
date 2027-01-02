// lotus: a mono pedal of time and space. A tape echo and a plate reverb,
// put together in three ways by SW1. The interface is
// flowerbox/core/effect.h. The knobs are in perennial's order, that of the
// signal chain, VR1 to VR6: tight, time, decay, space, tone, mix.
//
//   delay  (blue):  the space is far away. The note stays dry; its echoes
//                   come back reverberating.
//   bloom  (green): echo becomes space. The first echo is clear, and each
//                   repeat opens wider until they run together.
//   reverb (red):   you are inside the space. The note reverberates at once,
//                   and all of that echoes.
//
// Delay into reverb and reverb into delay would sound the same, but for the
// tape's saturation and wobble: linear effects can change places. So what
// differs is what is heard. With c, s = cos, sin of Space:
//
//            into the plate   into the tape       heard
//   delay    tape             in                  c tape + s plate
//   bloom    -                in                  tape
//   reverb   in               c in + s plate      tape + s plate
//
// and in bloom the tape's feedback goes through the diffuser. There is one
// tape, one plate and one diffuser, always running; SW1 moves the gains above
// in 20 ms, so changing order keeps the echoes and the tail. With Space at 0
// all three are the same tape echo. The input, "in" above, comes through the
// tight knob's high-pass; after "heard" come tone, mix with dry, limiter.
//
// While the effect is off nothing goes in and the feedback is off, so
// everything empties: switching on starts clean, and switching off stops a
// runaway.
#include "effect.h"
#include "daisysp.h"
#include "pedal_devkit.h"
#include "diffuser.h"
#include "plate.h"
#include "tape.h"
#include <cmath>

using namespace daisysp;

namespace effect
{
const char* const kKnobNames[kNumKnobs]
    = {"tight", "time", "decay", "space", "tone", "mix"};

enum Knob
{
    KNOB_TIGHT, // VR1, pot[0]
    KNOB_TIME,  // VR2, pot[1]
    KNOB_DECAY, // VR3, pot[2]
    KNOB_SPACE, // VR4, pot[3]
    KNOB_TONE,  // VR5, pot[4]
    KNOB_MIX,   // VR6, pot[5]
};

// Settings (flowerbox/core/effect.h), in Params::setting order:
//   order: SW1. Index 0 (delay) with the lever towards the USB-C ports, 1
//          (bloom) centre, 2 (reverb) away from them
//          (flowerbox/docs/pedal-kit.md "Controls in firmware").
//   tap:   FSW2, tap tempo. The values mean nothing: every change is a tap.
enum SettingIndex
{
    SET_ORDER,
    SET_TAP,
};
enum Order
{
    DELAY,
    BLOOM,
    REVERB,
    kNumOrders,
};
const char* const kOrderNames[] = {"delay", "bloom", "reverb", nullptr};
const char* const kTapNames[]   = {"a", "b", nullptr};
const Setting     kSettings[]   = {
    {"order", Source::kSw1, kOrderNames, BLOOM},
    {"tap", Source::kFsw2, kTapNames, 0},
    {},
};

namespace
{
// 582 KB of delay lines, in the SDRAM: too long for the memory inside the
// chip. SDRAM works only after hw.Init(); the Inits clear it.
float DSY_SDRAM_BSS tape_memory[lotus::Tape::kLineSamples];
float DSY_SDRAM_BSS plate_memory[lotus::Plate::kMemory];
float DSY_SDRAM_BSS diffuser_memory[lotus::Diffuser::kMemory];
lotus::Tape         tape;
lotus::Plate        plate;
lotus::Diffuser     diffuser;

// How much of each order is in use: moves towards 1 (selected) or 0 at this
// rate per sample, 20 ms at 48 kHz. They always add up to 1 at rest.
constexpr float kOrderFadeStep           = 1.0f / 960.0f;
int             order                    = BLOOM;
float           order_gain[kNumOrders]   = {0.0f, 1.0f, 0.0f};

// Whether the effect is on, from UpdateUi (main loop) for the audio code,
// and the gate it opens and closes in 5 ms.
volatile bool   effect_on = false;
constexpr float kGateStep = 1.0f / 240.0f;
float           gate      = 0.0f;

// Decay: RT60 kMinRt60 to kMaxRt60 up to kRunawayFrom on the knob. From there
// the tape's loop gain goes on up to kMaxLoopGain, so that it feeds itself;
// its saturation holds the level.
constexpr float kMinRt60     = 0.3f;
constexpr float kMaxRt60     = 10.0f;
constexpr float kRunawayFrom = 0.9f;
constexpr float kMaxLoopGain = 1.05f;
// Meanwhile the plate's RT60 goes back down to this.
constexpr float kRunawayRt60 = 2.0f;
// In reverb the plate dies away sooner than the echoes of it, or it would
// cover them.
constexpr float kNearSpace = 0.5f;
// The diffuser's coefficient with Space fully up
constexpr float kMaxDiffusion = 0.7f;
constexpr float kPlateLowCutHz = 100.0f;

// Output levels, as fractions of full scale, which is about 2.94 V peak at J3
// (flowerbox/docs/pedal-kit.md "Measured full scale"). verb-garden's values:
//   kLevelKnee: the limiter leaves everything below this alone.
//   kLevelMax:  it rounds off the rest and never passes this.
constexpr float kFullScaleVolts = 2.94f;
constexpr float kLevelKnee      = 1.0f / kFullScaleVolts;
constexpr float kLevelMax       = 1.5f / kFullScaleVolts;
// The plate saturates towards this, like the tape. A steady tone adds up in
// it: without this, a runaway or a long decay came to 0.8 to 1.2 V at J3
// (delay; bench, 2026-12-27). Normal playing, 0.15 V, stays
// almost clean.
constexpr float kPlateMax = 0.7f / kFullScaleVolts;

float          dry_gain  = 1.0f; // mix (VR6)
float          wet_gain  = 0.0f;
float          loop_gain = 0.0f; // the tape's feedback (VR3, VR2)
float          to_echo   = 1.0f; // cos and sin of Space (VR4)
float          to_space  = 0.0f;
float          diffusion = 0.0f;
lotus::OnePole tight;         // high-pass into tape and plate (VR1)
lotus::OnePole plate_low_cut;
lotus::OnePole tone;          // low-pass on the wet signal (VR5)

// Knob 0..1 -> value on a logarithmic scale from lo to hi
float KnobToLog(float knob, float lo, float hi)
{
    return lo * powf(hi / lo, knob);
}

// Straight up to kLevelKnee, then bends over to kLevelMax. SoftClip starts
// with a slope of 1 and stays within +-1 (DaisySP Source/Utility/dsp.h:242).
float Limit(float x)
{
    const float a = fabsf(x);
    if(a <= kLevelKnee)
        return x;
    constexpr float range = kLevelMax - kLevelKnee;
    return copysignf(kLevelKnee + range * SoftClip((a - kLevelKnee) / range), x);
}

// ------------------------------------------------------------- delay time

// VR2 or taps on FSW2, whichever was used last. Update() runs once per
// audio block, which is 1 ms, and so counts milliseconds.
class DelayTime
{
  public:
    // Returns the delay in ms.
    float Update(float knob, int tap)
    {
        now_++;
        if(tap != last_tap_)
        {
            // The first reading isn't a tap
            if(last_tap_ >= 0)
                Tap(knob);
            last_tap_ = tap;
        }
        // VR2 takes over from the taps once it is really turned; otherwise
        // it only has to move by more than its noise.
        if(fabsf(knob - held_knob_) > (tapped_ ? 0.02f : 0.003f))
        {
            held_knob_ = knob;
            tapped_    = false;
            ms_        = KnobToLog(knob, 40.0f, 1000.0f);
        }
        return ms_;
    }

  private:
    static constexpr uint32_t kMinMs = 40; // closer together is no tap
    static constexpr uint32_t kMaxMs = 2000;

    void Tap(float knob)
    {
        const uint32_t gap = now_ - tap_at_;
        if(tap_at_ != 0 && gap < kMinMs)
            return;
        tap_at_ = now_;
        if(gap > kMaxMs || gap == now_)
        {
            count_ = 0; // the first tap of a new tempo
            return;
        }
        // The mean of the gaps so far, unless this one is a new tempo; after
        // four, the older ones fade out.
        const float g = static_cast<float>(gap);
        if(count_ == 0 || fabsf(g - mean_) > 0.25f * mean_)
        {
            count_ = 1;
            mean_  = g;
        }
        else
        {
            if(count_ < 4)
                count_++;
            mean_ += (g - mean_) / static_cast<float>(count_);
        }
        ms_        = mean_;
        tapped_    = true;
        held_knob_ = knob;
    }

    uint32_t now_       = 0;
    uint32_t tap_at_    = 0; // 0: never
    int      last_tap_  = -1;
    int      count_     = 0; // gaps in mean_
    float    mean_      = 0.0f;
    bool     tapped_    = false;
    float    held_knob_ = -1.0f;
    float    ms_        = 200.0f;
};
DelayTime      delay_time;
volatile float delay_ms = 200.0f; // for LED2
} // namespace

void Init(float sample_rate)
{
    (void)sample_rate; // lotus::kSampleRate; core runs at 48 kHz
    tape.Init(tape_memory);
    plate.Init(plate_memory);
    diffuser.Init(diffuser_memory);
    plate_low_cut.SetFreq(kPlateLowCutHz);
}

void SetParams(const Params& p)
{
    const float* k = p.knob;
    order          = p.setting[SET_ORDER];

    // VR1: tight. Fully down = full bass (20 Hz, which also keeps DC out of
    // the tape), fully clockwise = 800 Hz, as on perennial.
    tight.SetFreq(KnobToLog(k[KNOB_TIGHT], 20.0f, 800.0f));

    // VR2: time, 40 ms to 1 s; or FSW2, up to 2 s. Farther walls: later
    // echoes and a larger plate, kMinSize at 40 ms to 1 at 1 s.
    const float ms = delay_time.Update(k[KNOB_TIME], p.setting[SET_TAP]);
    delay_ms       = ms;
    const float samples
        = fclamp(ms * 0.001f * lotus::kSampleRate, lotus::Tape::kMinDelay, lotus::Tape::kMaxDelay);
    tape.SetTime(samples);
    diffuser.SetTime(samples);
    const float far = fclamp(logf(ms / 40.0f) / logf(1000.0f / 40.0f), 0.0f, 1.0f);
    plate.SetSize(lotus::Plate::kMinSize + (1.0f - lotus::Plate::kMinSize) * far);

    // VR3: decay. One RT60 for the echoes and the plate, whatever the time.
    const float decay = k[KNOB_DECAY];
    const float rt60  = KnobToLog(fminf(decay / kRunawayFrom, 1.0f), kMinRt60, kMaxRt60);
    float gain = powf(10.0f, -3.0f * tape.Delay() / (lotus::kSampleRate * rt60));
    float plate_rt60 = order == REVERB ? kNearSpace * rt60 : rt60;
    if(decay > kRunawayFrom)
    {
        const float over = (decay - kRunawayFrom) / (1.0f - kRunawayFrom);
        gain += (kMaxLoopGain - gain) * over;
        plate_rt60 = KnobToLog(over, plate_rt60, kRunawayRt60);
    }
    loop_gain = gain * tape.Makeup();
    plate.SetRt60(plate_rt60);

    // VR4: space, from echo to reverberation
    const float space_angle = k[KNOB_SPACE] * HALFPI_F;
    to_echo                 = cosf(space_angle);
    to_space                = sinf(space_angle);
    diffusion               = kMaxDiffusion * k[KNOB_SPACE];

    // VR5: tone. Fully down = dark (800 Hz), fully clockwise = bright (12 kHz).
    tone.SetFreq(KnobToLog(k[KNOB_TONE], 800.0f, 12000.0f));

    // VR6: mix, the volume of echo and reverb, as on perennial. Up to noon
    // the dry signal stays at 0 dB and the wet comes up to 0 dB; from there
    // the dry signal fades out.
    const float m = 2.0f * k[KNOB_MIX];
    dry_gain      = fminf(2.0f - m, 1.0f);
    wet_gain      = fminf(m, 1.0f);
}

float Process(float in)
{
    gate = effect_on ? fminf(gate + kGateStep, 1.0f) : fmaxf(gate - kGateStep, 0.0f);
    for(int i = 0; i < kNumOrders; i++)
    {
        float& g = order_gain[i];
        g = i == order ? fminf(g + kOrderFadeStep, 1.0f) : fmaxf(g - kOrderFadeStep, 0.0f);
    }
    const float d = order_gain[DELAY];
    const float b = order_gain[BLOOM];
    const float r = order_gain[REVERB];

    tape.Move();
    diffuser.Move();
    const float x        = gate * tight.High(in);
    const float echo     = tape.Heard();
    const float repeat   = diffuser.Process(tape.Early(diffuser.Delay()), gate * b * diffusion);
    const float to_plate = plate_low_cut.High(d * gate * echo + r * x);
    const float cloud
        = to_space * kPlateMax * SoftClip(plate.Process(to_plate, gate) / kPlateMax);

    tape.Write((d + b + r * to_echo) * x + gate * (r * cloud + loop_gain * repeat));

    const float wet = tone.Low((d * to_echo + b + r) * echo + cloud);
    return Limit(dry_gain * in + wet_gain * wet);
}

// The delay lines are in the SDRAM, and one burst of work on that per audio
// block repeats at 1 kHz, which can be heard in an amp's FX loop, in bypass
// too (flowerbox/docs/fx-loop-tone.md). So spread it out.
bool SpreadWork()
{
    return true;
}

// LED2 shows the order, in the other pedals' colours for the same positions
// of SW1: blue delay, green bloom, red reverb. It dips once per delay time,
// down to 100 ms; below that it would only flicker.
void UpdateUi(daisy::pedal_devkit::Hardware& hw, const Params& p, bool on)
{
    effect_on = on;

    static uint32_t beat_at  = 0;
    static int      last_tap = 0;
    const uint32_t  now      = daisy::System::GetNow(); // ms since start
    const uint32_t  period   = static_cast<uint32_t>(delay_ms + 0.5f);
    if(p.setting[SET_TAP] != last_tap || now - beat_at >= 2 * period)
        beat_at = now; // in step with the taps
    else if(now - beat_at >= period)
        beat_at += period;
    last_tap = p.setting[SET_TAP];

    const bool  dip        = period >= 100 && now - beat_at < 50;
    const float brightness = dip ? 0.3f : 1.0f; // Led::Set cubes it
                                                // (libDaisy src/hid/led.cpp:32)
    const int t = p.setting[SET_ORDER];
    hw.led2.Set(t == 2 ? brightness : 0.0f,
                t == 1 ? brightness : 0.0f,
                t == 0 ? brightness : 0.0f); // red, green, blue
    hw.led2.Update();
}
} // namespace effect
