// Plate reverb: Jon Dattorro's figure-of-eight tank ("Effect Design,
// Part 1: Reverberator and Other Filters", J. Audio Eng. Soc. 45(9),
// 1997, Fig. 1 and Table 1), from verb-garden, with a size: all its delays
// scale together. Mono in, the left output taps out. The paper's delays are
// for 29761 Hz and are scaled to 48 kHz here.
#pragma once
#include "dsp.h"

namespace lotus
{
class Plate
{
  public:
    static constexpr float kMinSize = 0.4f;
    // Samples of the lines below, plus one each for interpolation
    static constexpr int kMemory = 41300;

    void Init(float* buf);
    // kMinSize to 1, the paper's. Once per audio block, before SetRt60.
    void SetSize(float size) { target_ = size; }
    // RT60 in seconds: sets the tank's decay gain.
    void SetRt60(float seconds);
    // `gate` (0..1) scales the feedback: 0 empties the tank within a second.
    float Process(float in, float gate);

  private:
    Allpass in1_, in2_, in3_, in4_;
    Allpass l_ap1_, l_ap2_, r_ap1_, r_ap2_;
    Line    l_d1_, l_d2_, r_d1_, r_d2_;

    float size_   = 1.0f;
    float target_ = 1.0f;
    float level_  = 1.0f;
    float decay_  = 0.0f;
    float damp_   = 0.0f; // one-pole low-pass coefficient in the tank
    float l_lp_   = 0.0f;
    float r_lp_   = 0.0f;
    float lfo_s_  = 0.0f; // quadrature LFO for the modulated allpasses
    float lfo_c_  = 1.0f;
    float lfo_w_  = 0.0f;
};
} // namespace lotus
