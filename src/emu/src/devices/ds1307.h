#pragma once

#include <array>
#include <cstdint>
#include <ctime>

// Host-backed DS1307. A read transaction uses one coherent calendar snapshot.
class Ds1307
{
public:
    void addressed(bool reading)
    {
        if (!reading)
        {
            expectingAddress_ = true;
            return;
        }
        const auto now = std::time(nullptr);
        std::tm calendar{};
        if (!localtime_r(&now, &calendar))
            return;
        registers_[0] = bcd(calendar.tm_sec);
        registers_[1] = bcd(calendar.tm_min);
        registers_[2] = bcd(calendar.tm_hour);
        registers_[3] = calendar.tm_wday + 1;
        registers_[4] = bcd(calendar.tm_mday);
        registers_[5] = bcd(calendar.tm_mon + 1);
        registers_[6] = bcd((calendar.tm_year + 1900) % 100);
    }

    void write(uint8_t value)
    {
        if (expectingAddress_)
        {
            address_ = value & 0x3f;
            expectingAddress_ = false;
            return;
        }
        // Keep the calendar host-backed, just like the RP5C01A model.
        if (address_ == 7)
            registers_[address_] = value & 0x93;
        else if (address_ > 7)
            registers_[address_] = value;
        advance();
    }

    uint8_t read()
    {
        const uint8_t result = registers_[address_];
        advance();
        return result;
    }

private:
    static uint8_t bcd(unsigned value) { return (value / 10) * 16 + value % 10; }
    void advance() { address_ = (address_ + 1) & 0x3f; }

    std::array<uint8_t, 64> registers_{};
    uint8_t address_ = 0;
    bool expectingAddress_ = true;
};
