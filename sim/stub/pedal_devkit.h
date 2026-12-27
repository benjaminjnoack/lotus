// Stands in for libDaisy's header, so that effect.cpp builds on a computer.
#pragma once
#include <cstdint>
#define DSY_SDRAM_BSS

namespace daisy
{
struct System
{
    static uint32_t GetNow() { return now; }
    static uint32_t now;
};
namespace pedal_devkit
{
class Hardware
{
  public:
    struct
    {
        void Set(float, float, float) {}
        void Update() {}
    } led2;
};
} // namespace pedal_devkit
} // namespace daisy
