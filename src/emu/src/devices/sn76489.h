#pragma once

#include <array>
#include <cstdint>
#include <functional>

#include "memoryIODevice.h"

class Sn76489 final : public MemoryIODevice
{
public:
    using SampleSink = std::function<void(int16_t)>;
    static constexpr uint32_t SampleRate = 48000;

    Sn76489(unsigned boardRevision, const uint32_t &cpuCycles, SampleSink sink);
    uint8_t in(uint8_t) override { return 0xff; }
    void out(uint8_t, uint8_t value) override;
    char *name() override { return name_; }
    void advance();

private:
    void clockChip();
    int level() const;
    void integrate(uint32_t cycles);

    static constexpr uint32_t NoiseSeed = 0x10000;
    char name_[8] = "sn76489";
    bool reverseBits_;
    const uint32_t &cpuCycles_;
    SampleSink sink_;
    uint32_t syncedCycle_;
    uint32_t cyclesToTick_;
    uint32_t samplePhase_ = 0;
    int64_t sampleSum_ = 0;
    double dcLevel_ = 0;

    unsigned latchedRegister_ = 0;
    std::array<uint16_t, 3> periods_{};
    std::array<unsigned, 4> counters_{};
    std::array<bool, 3> toneHigh_{};
    std::array<unsigned, 4> volumes_{15, 15, 15, 15};
    unsigned noiseControl_ = 0;
    uint32_t noiseShift_ = NoiseSeed;
    bool noiseHigh_ = false;
};
