// The bloom: six allpasses in series, inside the tape's loop. Each pass
// spreads the sound in time without making any frequency louder, so the loop
// stays as stable as the tape's own. With no diffusion it is a pure delay of
// Delay() samples, and with any it is one on average, so the echoes stay on
// the beat.
#pragma once
#include "dsp.h"

namespace lotus
{
class Diffuser
{
  public:
    static constexpr int kStages       = 6;
    static constexpr int kMaxSamples   = 7200; // 150 ms
    static constexpr int kMemory       = kMaxSamples + 4 * kStages;

    void Init(float* buf);
    // Once per audio block: the delay time it is part of, in samples.
    void SetTime(float samples);
    // Once per sample, before Process.
    void  Move();
    float Delay() const { return delay_; }
    // g: 0 (a delay) to about 0.7 (dense)
    float Process(float in, float g);

  private:
    Allpass stage_[kStages];
    float   pos_[kStages];
    float   target_[kStages];
    float   delay_ = 0.0f;
};
} // namespace lotus
