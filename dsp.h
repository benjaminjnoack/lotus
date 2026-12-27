// The small parts lotus is made of: delay line, allpass, first-order filter,
// sine, and the glide that moves a delay to a new length. From perennial's
// delay.h and echo.h and verb-garden's delay.h.
//
// A delay line's memory is handed to it, so that the samples can live in the
// external SDRAM and everything else in fast memory.
#pragma once
#include <cmath>

namespace lotus
{
constexpr float kSampleRate = 48000.0f; // core's
constexpr float kPi         = 3.14159265f;

class Line
{
  public:
    // `buf` holds `size` samples and is cleared here: SDRAM isn't at startup.
    void Init(float* buf, int size)
    {
        buf_  = buf;
        size_ = size;
        w_    = 0;
        for(int i = 0; i < size; i++)
            buf_[i] = 0.0f;
    }

    // x[n - d] for d = 1..size, where x[n] is the next Write().
    float Tap(int d) const
    {
        const int i = w_ - d;
        return buf_[i < 0 ? i + size_ : i];
    }

    // Linearly interpolated tap, 1 <= d <= size - 1.
    float TapFrac(float d) const
    {
        const int   di = static_cast<int>(d);
        const float a  = Tap(di);
        return a + (Tap(di + 1) - a) * (d - static_cast<float>(di));
    }

    void Write(float x)
    {
        buf_[w_] = x;
        w_       = w_ + 1 == size_ ? 0 : w_ + 1;
    }

  private:
    float* buf_  = nullptr;
    int    size_ = 0;
    int    w_    = 0;
};

// Schroeder allpass H(z) = (g + z^-d) / (1 + g z^-d):
//   w = x - g w[n-d], y = g w + w[n-d].
// At g = 0 it is a pure delay of d samples; at any g, d is its mean delay
// over all frequencies. The line holds w, so taps into it read the allpass's
// inner signal.
class Allpass
{
  public:
    void  Init(float* buf, int size) { line_.Init(buf, size); }
    float Process(float x, float g, float d)
    {
        const float wd = line_.TapFrac(d);
        const float w  = x - g * wd;
        line_.Write(w);
        return g * w + wd;
    }
    const Line& line() const { return line_; }

  private:
    Line line_;
};

// First-order low-pass, -3 dB at `hz` well below half the sample rate.
class OnePole
{
  public:
    void  SetFreq(float hz) { a_ = 1.0f - expf(-2.0f * kPi * hz / kSampleRate); }
    float Low(float in)
    {
        y_ += a_ * (in - y_);
        return y_;
    }
    float High(float in) { return in - Low(in); }

  private:
    float a_ = 1.0f;
    float y_ = 0.0f;
};

// A sine from 0, `hz` cycles a second.
class Lfo
{
  public:
    void  SetFreq(float hz) { step_ = hz / kSampleRate; }
    float Process()
    {
        phase_ += step_;
        if(phase_ >= 1.0f)
            phase_ -= 1.0f;
        return sinf(2.0f * kPi * phase_);
    }

  private:
    float step_  = 0.0f;
    float phase_ = 0.0f;
};

// Moves a delay one sample's worth towards its target, slowly, like a motor
// changing speed. The step is what bends the pitch: the sound plays at
// 1 - step times its speed. Lands exactly on the target.
inline float Glide(float pos, float target, float max_step)
{
    constexpr float kRate = 1.0f / (0.250f * kSampleRate);
    const float     diff  = target - pos;
    if(fabsf(diff) < 0.01f)
        return target;
    return pos + fmaxf(-max_step, fminf(max_step, diff * kRate));
}
} // namespace lotus
