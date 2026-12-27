#include "diffuser.h"

namespace lotus
{
namespace
{
// Its share of the delay time, up to kMaxSamples.
constexpr float kShare = 0.4f;
// How the stages divide it: uneven, so that their echoes interleave.
constexpr float kSplit[Diffuser::kStages] = {0.067f, 0.097f, 0.131f, 0.173f, 0.229f, 0.303f};
} // namespace

void Diffuser::Init(float* buf)
{
    for(int i = 0; i < kStages; i++)
    {
        const int size = static_cast<int>(kSplit[i] * kMaxSamples) + 3;
        stage_[i].Init(buf, size);
        buf += size;
    }
    SetTime(9600.0f);
    for(int i = 0; i < kStages; i++)
        pos_[i] = target_[i];
    Move();
}

void Diffuser::SetTime(float samples)
{
    const float total = fminf(kShare * samples, kMaxSamples);
    // Whole samples: at rest no stage interpolates, which would take
    // treble away on every pass.
    for(int i = 0; i < kStages; i++)
        target_[i] = floorf(kSplit[i] * total);
}

void Diffuser::Move()
{
    delay_ = 0.0f;
    for(int i = 0; i < kStages; i++)
    {
        pos_[i] = Glide(pos_[i], target_[i], 0.1f);
        delay_ += pos_[i];
    }
}

float Diffuser::Process(float in, float g)
{
    for(int i = 0; i < kStages; i++)
        in = stage_[i].Process(in, g, pos_[i]);
    return in;
}
} // namespace lotus
