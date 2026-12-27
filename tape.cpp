#include "tape.h"
#include "daisysp.h"

namespace lotus
{
namespace
{
// The saturation bends towards this level: 0.7 V peak, where full scale is
// about 2.94 V (flowerbox/docs/pedal-kit.md "Measured full scale"). Normal
// playing, 0.15 V, passes almost clean.
constexpr float kSatLevel = 0.7f / 2.94f;

// The saturation's working point, in units of kSatLevel, off centre for a
// little second harmonic. kBiasSlope is SoftClip's slope there.
constexpr float kBias      = 0.2f;
constexpr float kBiasDen   = 27.0f + 9.0f * kBias * kBias;
constexpr float kBiasOut   = kBias * (27.0f + kBias * kBias) / kBiasDen;
constexpr float kBiasSlope = ((27.0f + 3.0f * kBias * kBias) * kBiasDen
                              - 18.0f * kBias * kBias * (27.0f + kBias * kBias))
                             / (kBiasDen * kBiasDen);

float Saturate(float x)
{
    const float y = daisysp::SoftClip(x / kSatLevel + kBias) - kBiasOut;
    return y * (kSatLevel / kBiasSlope);
}

// Each pass takes away some treble and bass. At delays under
// kFilterSeconds there are more passes per second, so each takes less:
// otherwise only the middle would be left of a long decay.
constexpr float kLowPassHz     = 5000.0f;
constexpr float kLowCutHz      = 100.0f;
constexpr float kFilterSeconds = 0.200f;

// Samples of delay movement that bend the pitch by `ratio` (peak) at `hz`.
constexpr float Depth(float ratio, float hz)
{
    return ratio * kSampleRate / (2.0f * kPi * hz);
}

// Wobble: wow, flutter and drift, which keep a dense loop from ringing at
// fixed pitches. kWobble is the share of perennial's full depth.
constexpr float kWobble       = 0.3f;
constexpr float kWowHz        = 0.7f;
constexpr float kWowDepth     = kWobble * Depth(0.0058f, kWowHz); // 3 cents
constexpr float kFlutterHz    = 6.0f;
constexpr float kFlutterDepth = kWobble * Depth(0.0035f, kFlutterHz); // 2 cents
// Drift: noise through two low-passes. They leave an rms of 0.0040 for
// noise between -1 and 1, so this makes 4.5 samples rms.
constexpr float kDriftHz    = 1.5f;
constexpr float kDriftDepth = kWobble * 15.0f / 0.0040f;
} // namespace

void Tape::Init(float* buf)
{
    line_.Init(buf, kLineSamples);
    wow_.SetFreq(kWowHz);
    flutter_.SetFreq(kFlutterHz);
    drift_[0].SetFreq(kDriftHz);
    drift_[1].SetFreq(kDriftHz);
    SetTime(target_);
}

void Tape::SetTime(float samples)
{
    target_ = samples;
    // A first-order filter's loss well inside its band goes with the square
    // of the frequency ratio, hence the root.
    const float less = sqrtf(fminf(pos_ / (kFilterSeconds * kSampleRate), 1.0f));
    low_pass_.SetFreq(kLowPassHz / less);
    low_cut_.SetFreq(kLowCutHz * less);
    makeup_ = 1.0f + kLowCutHz / kLowPassHz * less * less;
}

void Tape::Move()
{
    pos_              = Glide(pos_, target_, 0.7f);
    noise_            = noise_ * 1664525u + 1013904223u; // Numerical Recipes' LCG
    const float white = static_cast<float>(static_cast<int32_t>(noise_)) / 2147483648.0f;
    wobble_           = kWowDepth * wow_.Process() + kFlutterDepth * flutter_.Process()
              + kDriftDepth * drift_[1].Low(drift_[0].Low(white));
}

void Tape::Write(float in)
{
    line_.Write(low_cut_.High(low_pass_.Low(Saturate(in))));
}
} // namespace lotus
