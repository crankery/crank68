#include "audioOutput.h"

#include <fstream>
#include <stdexcept>

#include "devices/sn76489.h"

#ifdef __APPLE__
#include <AudioToolbox/AudioToolbox.h>
#include <algorithm>
#include <array>
#include <atomic>
#endif

namespace
{
class WavOutput final : public AudioOutput
{
public:
    explicit WavOutput(const std::string &path)
    {
        file_.exceptions(std::ios::badbit | std::ios::failbit);
        file_.open(path, std::ios::binary);
        header();
    }

    void sample(int16_t value) override
    {
        if (bytes_ > UINT32_MAX - 38)
            throw std::runtime_error("WAV capture reached its size limit");
        littleEndian(static_cast<uint16_t>(value), 2);
        bytes_ += 2;
    }

    void finish() override
    {
        file_.seekp(0);
        header();
        file_.close();
    }

private:
    void littleEndian(uint32_t value, unsigned bytes)
    {
        for (unsigned shift = 0; shift < bytes * 8; shift += 8)
            file_.put(static_cast<char>((value >> shift) & 0xff));
    }

    void header()
    {
        file_.write("RIFF", 4);
        littleEndian(36 + bytes_, 4);
        file_.write("WAVEfmt ", 8);
        littleEndian(16, 4);
        littleEndian(1, 2); // PCM
        littleEndian(1, 2); // Mono
        littleEndian(Sn76489::SampleRate, 4);
        littleEndian(Sn76489::SampleRate * 2, 4);
        littleEndian(2, 2); // Sample size in bytes
        littleEndian(16, 2);
        file_.write("data", 4);
        littleEndian(bytes_, 4);
    }

    std::ofstream file_;
    uint32_t bytes_ = 0;
};

#ifdef __APPLE__
void checkAudio(OSStatus status)
{
    if (status != noErr)
        throw std::runtime_error("Audio Queue error " + std::to_string(status));
}

class SpeakerOutput final : public AudioOutput
{
public:
    SpeakerOutput()
    {
        AudioStreamBasicDescription format{};
        format.mSampleRate = Sn76489::SampleRate;
        format.mFormatID = kAudioFormatLinearPCM;
        format.mFormatFlags = kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked;
        format.mBytesPerPacket = sizeof(int16_t);
        format.mFramesPerPacket = 1;
        format.mBytesPerFrame = sizeof(int16_t);
        format.mChannelsPerFrame = 1;
        format.mBitsPerChannel = 16;
        checkAudio(AudioQueueNewOutput(&format, refill, this, nullptr, nullptr, 0, &queue_));
        try
        {
            for (unsigned i = 0; i < 3; ++i)
            {
                AudioQueueBufferRef buffer = nullptr;
                checkAudio(AudioQueueAllocateBuffer(queue_, BufferSamples * sizeof(int16_t), &buffer));
                checkAudio(enqueue(buffer));
            }
            checkAudio(AudioQueueStart(queue_, nullptr));
        }
        catch (...)
        {
            AudioQueueDispose(queue_, true);
            throw;
        }
    }

    ~SpeakerOutput() override { AudioQueueDispose(queue_, true); }

    void sample(int16_t value) override
    {
        const unsigned write = written_.load(std::memory_order_relaxed);
        if (write - consumed_.load(std::memory_order_acquire) < ring_.size())
        {
            ring_[write % ring_.size()] = value;
            written_.store(write + 1, std::memory_order_release);
        }
    }

private:
    static constexpr unsigned BufferSamples = 256;

    static void refill(void *context, AudioQueueRef, AudioQueueBufferRef buffer)
    {
        static_cast<SpeakerOutput *>(context)->enqueue(buffer);
    }

    OSStatus enqueue(AudioQueueBufferRef buffer)
    {
        auto *samples = static_cast<int16_t *>(buffer->mAudioData);
        const unsigned read = consumed_.load(std::memory_order_relaxed);
        const unsigned count = std::min(BufferSamples, written_.load(std::memory_order_acquire) - read);
        for (unsigned i = 0; i < count; ++i)
            samples[i] = ring_[(read + i) % ring_.size()];
        consumed_.store(read + count, std::memory_order_release);
        std::fill(samples + count, samples + BufferSamples, 0);
        buffer->mAudioDataByteSize = BufferSamples * sizeof(int16_t);
        return AudioQueueEnqueueBuffer(queue_, buffer, 0, nullptr);
    }

    AudioQueueRef queue_ = nullptr;
    // CPU thread writes samples. The Audio Queue callback consumes them.
    std::array<int16_t, 4096> ring_{};
    std::atomic<unsigned> written_{0};
    std::atomic<unsigned> consumed_{0};
};
#endif
}

std::unique_ptr<AudioOutput> AudioOutput::speakers()
{
#ifdef __APPLE__
    return std::make_unique<SpeakerOutput>();
#else
    throw std::runtime_error("Live audio requires macOS. Use --audio-wav to capture PCM.");
#endif
}

std::unique_ptr<AudioOutput> AudioOutput::wav(const std::string &path)
{
    return std::make_unique<WavOutput>(path);
}
