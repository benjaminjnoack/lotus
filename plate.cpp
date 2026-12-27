// Dattorro plate (plate.h). Figure and constants from J. Dattorro,
// "Effect Design, Part 1", JAES 45(9), 1997: Fig. 1, Table 1.
#include "plate.h"

namespace lotus
{
namespace
{
// Paper rate -> 48 kHz: 48000 / 29761
constexpr float kScale = 48000.0f / 29761.0f;

// Table 1 coefficients
constexpr float kInDiff1    = 0.75f;
constexpr float kInDiff2    = 0.625f;
constexpr float kDecayDiff1 = 0.70f; // tank allpass 1, sign reversed (Fig. 1)
constexpr float kDecayDiff2 = 0.50f;

// Delays at 48 kHz. Input diffusers: Table 1's 142, 107, 379, 277.
constexpr int kIn1 = 229, kIn2 = 173, kIn3 = 611, kIn4 = 447;
// Left half of the tank: modulated allpass 672, delay 4453, allpass 1800,
// delay 3720. Right half: 908, 4217, 2656, 3163.
constexpr int kLAp1 = 1084, kLD1 = 7182, kLAp2 = 2903, kLD2 = 6000;
constexpr int kRAp1 = 1464, kRD1 = 6801, kRAp2 = 4284, kRD2 = 5101;

// The modulated allpasses' excursion: 16 samples at 29761 Hz, at about 1 Hz.
constexpr float kExcursion = 16.0f * kScale;
constexpr int   kExcursionRoom = 28;
constexpr float kLfoHz     = 1.0f;

static_assert(kIn1 + kIn2 + kIn3 + kIn4 + kLAp1 + kLD1 + kLAp2 + kLD2 + kRAp1 + kRD1 + kRAp2
                      + kRD2 + 12 + 2 * kExcursionRoom
                  <= Plate::kMemory,
              "Plate::kMemory is too small");

// Tank damping: one-pole low-pass at this corner. The paper's 0.0005 is
// almost no damping; a gentle roll-off keeps the tail from sounding
// metallic.
constexpr float kDampHz = 8000.0f;

// Loop length of the tank: 672 + 4453 + 1800 + 3720 + 908 + 4217 + 2656
// + 3163 = 21589 samples at 29761 Hz. The decay gain is applied four
// times per round trip (Fig. 1).
constexpr float kLoopSeconds = 21589.0f / 29761.0f;

// Output taps for the left output (Table 2 of the paper, "yL"), scaled
constexpr float kTap1 = 429.0f;  // +266 in the right delay 4217
constexpr float kTap2 = 4797.0f; // +2974 in the right delay 4217
constexpr float kTap3 = 3085.0f; // -1913 in the right allpass 2656
constexpr float kTap4 = 3219.0f; // +1996 in the right delay 3163
constexpr float kTap5 = 3210.0f; // -1990 in the left delay 4453
constexpr float kTap6 = 302.0f;  // -187 in the left allpass 1800
constexpr float kTap7 = 1719.0f; // -1066 in the left delay 3720
} // namespace

void Plate::Init(float* buf)
{
    const auto take = [&buf](auto& part, int delay) {
        part.Init(buf, delay + 1);
        buf += delay + 1;
    };
    take(in1_, kIn1);
    take(in2_, kIn2);
    take(in3_, kIn3);
    take(in4_, kIn4);
    take(l_ap1_, kLAp1 + kExcursionRoom);
    take(l_d1_, kLD1);
    take(l_ap2_, kLAp2);
    take(l_d2_, kLD2);
    take(r_ap1_, kRAp1 + kExcursionRoom);
    take(r_d1_, kRD1);
    take(r_ap2_, kRAp2);
    take(r_d2_, kRD2);
    lfo_w_ = 2.0f * kPi * kLfoHz / kSampleRate;
    damp_  = expf(-2.0f * kPi * kDampHz / kSampleRate);
    SetRt60(2.0f);
}

void Plate::SetRt60(float seconds)
{
    // decay^(4 * T / loop) = 10^-3
    decay_ = fminf(powf(10.0f, -3.0f * kLoopSeconds * size_ / (4.0f * seconds)), 0.97f);
    // 0.6 in the paper; 0.42 brings the plate's average steady-state gain
    // over 100 Hz-4 kHz to -1.3 dB at RT60 1.7 s and full size (verb-garden,
    // host simulation, 2026-12-15). At the same RT60 a smaller tank goes
    // round more often and adds up to more.
    level_ = 0.42f * sqrtf(size_);
}

float Plate::Process(float in, float gate)
{
    // The longest line, 7182 samples, then moves at most a quarter sample
    // per sample
    size_         = fabsf(target_ - size_) < 1e-5f
                        ? target_
                        : size_ + fmaxf(-3.5e-5f, fminf(3.5e-5f, (target_ - size_) / 12000.0f));
    const float s = size_;
    const float g = gate * decay_;

    // Quadrature LFO ("magic circle", stable for small w)
    lfo_s_ += lfo_w_ * lfo_c_;
    lfo_c_ -= lfo_w_ * lfo_s_;

    float x = in1_.Process(in, kInDiff1, kIn1 * s);
    x       = in2_.Process(x, kInDiff1, kIn2 * s);
    x       = in3_.Process(x, kInDiff2, kIn3 * s);
    x       = in4_.Process(x, kInDiff2, kIn4 * s);

    // Ends of the two halves, from earlier samples
    const float l_end = l_d2_.TapFrac(kLD2 * s);
    const float r_end = r_d2_.TapFrac(kRD2 * s);

    // Left half
    const float l     = l_ap1_.Process(x + g * r_end, -kDecayDiff1, kLAp1 * s + kExcursion * lfo_s_);
    const float l_out = l_d1_.TapFrac(kLD1 * s);
    l_d1_.Write(l);
    l_lp_ = l_out + damp_ * (l_lp_ - l_out);
    l_d2_.Write(l_ap2_.Process(g * l_lp_, kDecayDiff2, kLAp2 * s));

    // Right half
    const float r     = r_ap1_.Process(x + g * l_end, -kDecayDiff1, kRAp1 * s + kExcursion * lfo_c_);
    const float r_out = r_d1_.TapFrac(kRD1 * s);
    r_d1_.Write(r);
    r_lp_ = r_out + damp_ * (r_lp_ - r_out);
    r_d2_.Write(r_ap2_.Process(g * r_lp_, kDecayDiff2, kRAp2 * s));

    const float y = r_d1_.TapFrac(kTap1 * s) + r_d1_.TapFrac(kTap2 * s)
                    - r_ap2_.line().TapFrac(kTap3 * s) + r_d2_.TapFrac(kTap4 * s)
                    - l_d1_.TapFrac(kTap5 * s) - l_ap2_.line().TapFrac(kTap6 * s)
                    - l_d2_.TapFrac(kTap7 * s);
    return level_ * y;
}
} // namespace lotus
