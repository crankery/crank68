#include "sn76489.h"

#include <algorithm>
#include <utility>

namespace
{
constexpr uint32_t CpuClock = 1000000;
// The 4 MHz board oscillator drives the chip's counters at clock / 16.
constexpr uint32_t CyclesPerTick = 4;
// Four channels of headroom, with 2 dB attenuation steps and a silent code.
constexpr std::array<int, 16> Amplitude{
    8191, 6506, 5168, 4105, 3261, 2590, 2058, 1634,
    1298, 1031, 819, 651, 517, 411, 326, 0
};

uint8_t reverseBits(uint8_t value)
{
    value = ((value & 0x55) << 1) | ((value >> 1) & 0x55);
    value = ((value & 0x33) << 2) | ((value >> 2) & 0x33);
    return (value << 4) | (value >> 4);
}

unsigned tonePeriod(uint16_t period)
{
    return period == 0 ? 0x400 : period;
}
}

Sn76489::Sn76489(unsigned boardRevision, const uint32_t &cpuCycles, SampleSink sink)
    : MemoryIODevice(6, 0, 1), reverseBits_(boardRevision == 1), cpuCycles_(cpuCycles),
      sink_(std::move(sink)), syncedCycle_(cpuCycles), cyclesToTick_(CyclesPerTick)
{
}

void Sn76489::out(uint8_t, uint8_t value)
{
    advance();
    if (reverseBits_)
        value = reverseBits(value);
    const bool latch = (value & 0x80) != 0;
    if (latch)
        latchedRegister_ = (value >> 4) & 7;

    const unsigned channel = latchedRegister_ / 2;
    if (latchedRegister_ & 1)
        volumes_[channel] = value & 15;
    else if (channel == 3)
    {
        noiseControl_ = value & 7;
        noiseShift_ = NoiseSeed;
    }
    else if (latch)
        periods_[channel] = (periods_[channel] & 0x3f0) | (value & 15);
    else
        periods_[channel] = (periods_[channel] & 15) | ((value & 0x3f) << 4);
}

void Sn76489::clockChip()
{
    for (unsigned channel = 0; channel < toneHigh_.size(); ++channel)
    {
        if (counters_[channel] > 1)
            --counters_[channel];
        else
        {
            toneHigh_[channel] = !toneHigh_[channel];
            counters_[channel] = tonePeriod(periods_[channel]);
        }
    }

    if (counters_[3] > 1)
    {
        --counters_[3];
        return;
    }

    const unsigned rate = noiseControl_ & 3;
    counters_[3] = rate == 3 ? 2 * tonePeriod(periods_[2]) : (32u << rate);
    // SN76489A taps bits 2 and 3 for white noise, and bit 2 for periodic noise.
    bool feedback = (noiseShift_ & 4) != 0;
    if (noiseControl_ & 4)
        feedback ^= (noiseShift_ & 8) != 0;
    noiseShift_ = (noiseShift_ >> 1) | (feedback ? NoiseSeed : 0);
    noiseHigh_ = (noiseShift_ & 1) != 0;
}

int Sn76489::level() const
{
    int mixed = noiseHigh_ ? Amplitude[volumes_[3]] : 0;
    for (unsigned channel = 0; channel < toneHigh_.size(); ++channel)
        if (toneHigh_[channel])
            mixed += Amplitude[volumes_[channel]];
    return mixed;
}

void Sn76489::integrate(uint32_t cycles)
{
    const int mixed = level();
    const uint32_t elapsed = cycles * SampleRate;
    const uint32_t portion = std::min(elapsed, CpuClock - samplePhase_);
    sampleSum_ += int64_t(mixed) * portion;
    samplePhase_ += portion;
    if (samplePhase_ == CpuClock)
    {
        // Average over the sample period and remove the chip's DC offset.
        const double sample = double(sampleSum_) / CpuClock;
        dcLevel_ += (sample - dcLevel_) / 256;
        sink_(static_cast<int16_t>(sample - dcLevel_));
        samplePhase_ = elapsed - portion;
        sampleSum_ = int64_t(mixed) * samplePhase_;
    }
}

void Sn76489::advance()
{
    uint32_t remaining = cpuCycles_ - syncedCycle_;
    syncedCycle_ = cpuCycles_;
    while (remaining > 0)
    {
        const uint32_t cycles = std::min(remaining, cyclesToTick_);
        integrate(cycles);
        remaining -= cycles;
        cyclesToTick_ -= cycles;
        if (cyclesToTick_ == 0)
        {
            clockChip();
            cyclesToTick_ = CyclesPerTick;
        }
    }
}
