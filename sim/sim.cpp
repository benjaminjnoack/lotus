// Runs effect.cpp on a computer, as core/ does on the pedal: SetParams once
// per 48 samples, Process for each. lotus_sim.py loads it.
#include "effect.h"
#include "pedal_devkit.h"

uint32_t daisy::System::now = 0;

namespace
{
daisy::pedal_devkit::Hardware hw;
effect::Params                params;
bool                          on = true;
} // namespace

extern "C" void sim_init()
{
    effect::Init(48000.0f);
}

extern "C" void sim_set(const float* knobs, int order, int tap, int fx)
{
    for(int i = 0; i < effect::kNumKnobs; i++)
        params.knob[i] = knobs[i];
    params.setting[0] = order;
    params.setting[1] = tap;
    on                = fx != 0;
}

// n: a multiple of 48
extern "C" void sim_run(const float* in, float* out, int n)
{
    for(int i = 0; i < n; i++)
    {
        if(i % 48 == 0)
        {
            daisy::System::now++;
            effect::UpdateUi(hw, params, on);
            effect::SetParams(params);
        }
        out[i] = effect::Process(in[i]);
    }
}
