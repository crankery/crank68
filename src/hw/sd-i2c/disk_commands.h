#pragma once

#include <stdint.h>
#include <string.h>

namespace i2c_disk
{
constexpr uint8_t NameBytes = 13;
constexpr uint16_t SectorBytes = 256;
constexpr uint8_t Tracks = 128, SectorsPerTrack = 32;
constexpr uint32_t ImageBytes = uint32_t(Tracks) * SectorsPerTrack * SectorBytes;

inline char upper(char c)
{
    return c >= 'a' && c <= 'z' ? c - ('a' - 'A') : c;
}

inline bool validName(const char *name)
{
    unsigned length = 0;
    while (name[length] && name[length] != '.')
    {
        const char c = upper(name[length++]);
        if (length > 8 || !((c >= 'A' && c <= 'Z') ||
                            (c >= '0' && c <= '9') || c == '_' || c == '-'))
            return false;
    }
    return length && name[length] == '.' && upper(name[length + 1]) == 'D' &&
           upper(name[length + 2]) == 'S' && upper(name[length + 3]) == 'K' &&
           name[length + 4] == '\0';
}

inline bool isCommand(uint8_t command)
{
    switch (command)
    {
    case 'I': case 'B': case 'P': case 'M': case 'G': case 'L': case 'N':
        return true;
    default:
        return false;
    }
}

// One write transaction begins with the command. A repeated START exposes
// any reply. The current image and the directory cursor survive STOP.
template<class Storage>
class Commands
{
public:
    explicit Commands(Storage &storage) : storage_(storage) {}

    bool begin(uint8_t command)
    {
        command_ = command;
        received_ = outAt_ = outSize_ = 0;
        complete_ = false;
        switch (command)
        {
        case 'I': case 'B': case 'P':
            return storage_.ready(mounted_);
        case 'G':
            memset(buffer_, 0, NameBytes);
            if (storage_.ready(mounted_))
                memcpy(buffer_, mounted_, NameBytes);
            outSize_ = NameBytes;
            return true;
        case 'L': case 'N':
            memset(buffer_, 0, NameBytes);
            if (!storage_.list(command == 'L', reinterpret_cast<char *>(buffer_)))
                return false;
            outSize_ = NameBytes;
            return true;
        case 'M':
            memset(buffer_, 0, NameBytes);
            return true;
        default:
            return false;
        }
    }

    bool write(uint8_t value)
    {
        if (complete_)
            return false;
        if (command_ == 'M')
        {
            if (value)
            {
                if (received_ == NameBytes - 1)
                {
                    complete_ = true;
                    return false;
                }
                buffer_[received_++] = upper(static_cast<char>(value));
                return true;
            }
            complete_ = true;
            const auto name = reinterpret_cast<const char *>(buffer_);
            if (!validName(name) || !storage_.mountable(name))
                return false;
            memcpy(mounted_, name, NameBytes);
            return true;
        }

        if (command_ != 'B' && command_ != 'P')
            return false;
        if (!received_)
        {
            track_ = value;
            ++received_;
            complete_ = track_ >= Tracks;
            return !complete_;
        }
        if (received_ == 1)
        {
            if (!value || value > SectorsPerTrack)
            {
                complete_ = true;
                return false;
            }
            offset_ = (uint32_t(track_) * SectorsPerTrack + value - 1) * SectorBytes;
            ++received_;
            if (command_ == 'P')
                return true;
            complete_ = true;
            if (!storage_.read(mounted_, offset_, buffer_))
                return false;
            outSize_ = SectorBytes;
            return true;
        }
        buffer_[received_++ - 2] = value;
        if (received_ != 2 + SectorBytes)
            return true;
        complete_ = true;
        return storage_.write(mounted_, offset_, buffer_);
    }

    uint8_t read() { return outAt_ < outSize_ ? buffer_[outAt_++] : 0; }

private:
    Storage &storage_;
    char mounted_[NameBytes] = "FLEX.DSK";
    uint8_t buffer_[SectorBytes];
    uint16_t received_ = 0, outAt_ = 0, outSize_ = 0;
    uint8_t command_ = 0, track_ = 0;
    uint32_t offset_ = 0;
    bool complete_ = false;
};
}
