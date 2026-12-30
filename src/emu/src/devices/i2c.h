#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "ds1307.h"
#include "memoryIODevice.h"
#include "../../../hw/sd-i2c/disk_commands.h"

// The C68 expansion board as seen through the PCF8584's parallel registers.
class I2c final : public MemoryIODevice
{
public:
    static constexpr unsigned MaxEeproms = 4;

    I2c(const std::vector<std::string> &eepromImages, const std::optional<std::string> &sdImage,
        const std::optional<std::string> &sdDirectory = std::nullopt);
    uint8_t in(uint8_t port) override;
    void out(uint8_t port, uint8_t value) override;
    char *name() override { return name_; }

private:
    enum class Phase { Idle, Address, Transmit, Receive, ReceiveDone, NoTarget };

    struct Eeprom
    {
        std::array<uint8_t, 65536> data;
        uint16_t address = 0;
    };

    void addressTarget(uint8_t addressByte);
    void stop();
    bool transmit(uint8_t value);
    uint8_t receive();
    uint8_t &setupRegister();
    bool writeSd(uint8_t value);
    uint8_t readSd();
    friend class i2c_disk::Commands<I2c>;
    void scanImages();
    const std::filesystem::path *findImage(const char *name) const;
    bool ready(const char *name) const;
    bool mountable(const char *name);
    bool validImage(const char *name) const;
    bool list(bool first, char *name);
    bool read(const char *name, uint32_t offset, uint8_t *buffer);
    bool write(const char *name, uint32_t offset, const uint8_t *buffer);

    char name_[16] = "i2c";
    std::vector<Eeprom> eeproms_;
    unsigned addressBytes_ = 0;
    uint8_t addressHigh_ = 0;
    std::optional<std::string> sdImage_;
    std::optional<std::string> sdDirectory_;
    std::map<std::string, std::filesystem::path> sdImages_;
    std::vector<std::string> sdListing_;
    size_t sdListIndex_ = 0;
    i2c_disk::Commands<I2c> disk_{*this};
    std::fstream sdFile_;
    std::string sdFilename_;
    uint8_t sdCommand_ = 0;
    uint32_t sdSize_ = 0;
    unsigned sdSizeByte_ = 0;
    Ds1307 rtc_;

    Phase phase_ = Phase::Idle;
    uint8_t target_ = 0;
    uint8_t control_ = 0;
    uint8_t status_ = 0x80;
    uint8_t data_ = 0;
    uint8_t ownAddress_ = 0;
    uint8_t clockReg_ = 0;
    uint8_t vectorReg_ = 0;
};
