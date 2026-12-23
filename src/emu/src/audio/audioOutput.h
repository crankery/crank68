#pragma once

#include <cstdint>
#include <memory>
#include <string>

class AudioOutput
{
public:
    virtual ~AudioOutput() = default;
    virtual void sample(int16_t value) = 0;
    virtual void finish() {}

    static std::unique_ptr<AudioOutput> speakers();
    static std::unique_ptr<AudioOutput> wav(const std::string &path);
};
