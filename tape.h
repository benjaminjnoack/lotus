// The tape: perennial's tape delay (its echo.cpp) with the loop opened up, so
// that effect.cpp can put things into it. Two taps read the same tape: the
// one that is heard, one delay time back, and an earlier one for a feedback
// path that has a delay of its own.
#pragma once
#include "dsp.h"
#include <cstdint>

namespace lotus
{
class Tape
{
  public:
    static constexpr float kMinDelay = 0.040f * kSampleRate;
    static constexpr float kMaxDelay = 2.0f * kSampleRate;
    // Room for the wobble on top of the longest delay (under 100 samples)
    static constexpr int kLineSamples = static_cast<int>(kMaxDelay) + 1000;

    void Init(float* buf);
    // Once per audio block. `samples` is kMinDelay..kMaxDelay.
    void SetTime(float samples);

    // Once per sample, in this order: Move, the taps, Write.
    void  Move();
    float Heard() const { return line_.TapFrac(pos_ + wobble_); }
    float Early(float samples_before) const
    {
        return line_.TapFrac(fmaxf(pos_ + wobble_ - samples_before, 1.0f));
    }
    // Saturates and filters what is recorded.
    void Write(float in);

    // The delay now, on its way to SetTime's.
    float Delay() const { return pos_; }
    // Loop gain that makes up for the filters: they pass 1 / Makeup() at
    // most.
    float Makeup() const { return makeup_; }

  private:
    Line     line_;
    OnePole  low_pass_;
    OnePole  low_cut_;
    Lfo      wow_;
    Lfo      flutter_;
    OnePole  drift_[2];
    uint32_t noise_  = 1;
    float    target_ = 9600.0f;
    float    pos_    = 9600.0f;
    float    wobble_ = 0.0f;
    float    makeup_ = 1.0f;
};
} // namespace lotus
