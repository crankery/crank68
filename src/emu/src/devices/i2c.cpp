#include "i2c.h"

#include <cctype>
#include <filesystem>
#include <limits>
#include <set>
#include <stdexcept>

namespace
{
constexpr uint8_t EepromBase = 0x50, SdAddress = 0x55, RtcAddress = 0x68;
// S1 control and status bits used by the polled two-wire master.
constexpr uint8_t Pin = 0x80, Eso = 0x40, Es1 = 0x20, Es2 = 0x10;
constexpr uint8_t Start = 0x04, Stop = 0x02, Ack = 0x01;
constexpr uint8_t LastBit = 0x08, BusFree = 0x01;
}

I2c::I2c(const std::vector<std::string> &eepromImages, const std::optional<std::string> &sdImage,
         const std::optional<std::string> &sdDirectory)
    : MemoryIODevice(0x9, 0x0, 2), sdImage_(sdImage), sdDirectory_(sdDirectory)
{
    if (eepromImages.size() > MaxEeproms)
        throw std::runtime_error("I2C board has four EEPROM sockets");
    eeproms_.resize(eepromImages.size());
    for (size_t i = 0; i < eeproms_.size(); ++i)
    {
        const auto &path = eepromImages[i];
        auto &data = eeproms_[i].data;
        std::ifstream image(path, std::ios::binary | std::ios::ate);
        if (!image)
            throw std::runtime_error("Cannot open EEPROM image: " + path);
        if (image.tellg() != std::streamoff(data.size()))
            throw std::runtime_error("EEPROM image must be exactly 64 KiB: " + path);
        image.seekg(0);
        if (!image.read(reinterpret_cast<char *>(data.data()), data.size()))
            throw std::runtime_error("Cannot read EEPROM image: " + path);
    }
    if (sdImage_)
    {
        if (!std::filesystem::is_regular_file(*sdImage_) ||
            !std::fstream(*sdImage_, std::ios::binary | std::ios::in | std::ios::out))
            throw std::runtime_error("Cannot open I2C SD image for read/write: " + *sdImage_);
    }
    if (sdDirectory_ && !std::filesystem::is_directory(*sdDirectory_))
        throw std::runtime_error("Cannot open I2C SD directory: " + *sdDirectory_);
    scanImages();
}

uint8_t &I2c::setupRegister()
{
    if (!(control_ & Eso) && (control_ & Es1))
        return clockReg_;
    return (control_ & Es2) ? vectorReg_ : ownAddress_;
}

uint8_t I2c::in(uint8_t port)
{
    if (port == 1)
    {
        if (!(control_ & Eso))
            return (control_ & ~Pin) | (status_ & Pin);
        return status_ | (phase_ == Phase::Idle ? BusFree : 0);
    }
    if (!(control_ & Eso) || (control_ & Es2))
        return setupRegister();

    // The first S0 read returns the address byte. Each read in receiver
    // mode fills S0 with the next byte, using the current ACK setting.
    const uint8_t result = data_;
    if (phase_ == Phase::Receive)
    {
        data_ = receive();
        status_ = 0;
        if (!(control_ & Ack))
        {
            status_ = LastBit;
            phase_ = Phase::ReceiveDone;
        }
    }
    return result;
}

void I2c::out(uint8_t port, uint8_t value)
{
    if (port == 1)
    {
        control_ = value;
        if (!(value & Eso) || (value & Stop))
            stop();
        if (!(value & Eso))
            return;
        if (value & Pin)
            status_ = Pin;
        if (value & Start)
        {
            // A repeated START with PIN clear takes its address on the
            // following S0 write. An initial START uses the staged address.
            if (phase_ == Phase::Idle || (value & Pin))
                addressTarget(data_);
            else
            {
                phase_ = Phase::Address;
                status_ = Pin;
            }
        }
        return;
    }
    if (!(control_ & Eso) || (control_ & Es2))
    {
        setupRegister() = value;
        return;
    }

    data_ = value;
    if (phase_ == Phase::Address)
        addressTarget(value);
    else if (phase_ == Phase::Transmit)
        status_ = transmit(value) ? 0 : LastBit;
    else if (phase_ == Phase::NoTarget)
        status_ = LastBit;
}

void I2c::addressTarget(uint8_t addressByte)
{
    target_ = addressByte >> 1;
    const bool reading = addressByte & 1;
    phase_ = reading ? Phase::Receive : Phase::Transmit;
    status_ = 0;
    if (target_ == SdAddress)
    {
        if (!reading)
            sdCommand_ = 0;
    }
    else if (target_ == RtcAddress)
        rtc_.addressed(reading);
    else if (target_ >= EepromBase && target_ < EepromBase + eeproms_.size())
        addressBytes_ = 0;
    else
    {
        phase_ = Phase::NoTarget;
        status_ = LastBit;
    }
}

void I2c::stop()
{
    phase_ = Phase::Idle;
    status_ = Pin;
    if (sdFile_.is_open())
        sdFile_.close();
}

bool I2c::transmit(uint8_t value)
{
    if (target_ == SdAddress)
        return writeSd(value);
    if (target_ == RtcAddress)
    {
        rtc_.write(value);
        return true;
    }
    auto &chip = eeproms_[target_ - EepromBase];
    if (addressBytes_ == 0)
    {
        addressHigh_ = value;
        addressBytes_ = 1;
    }
    else if (addressBytes_ == 1)
    {
        chip.address = (uint16_t(addressHigh_) << 8) | value;
        addressBytes_ = 2;
    }
    // With WP asserted, the chip ACKs data but leaves the image intact.
    return true;
}

uint8_t I2c::receive()
{
    if (target_ == SdAddress)
        return readSd();
    if (target_ == RtcAddress)
        return rtc_.read();
    auto &chip = eeproms_[target_ - EepromBase];
    return chip.data[chip.address++];
}

bool I2c::writeSd(uint8_t value)
{
    // FLEX uses fixed-size block commands. Keep the sketch's file commands
    // available for protocol bring-up.
    if (!sdCommand_)
    {
        sdCommand_ = value;
        if (i2c_disk::isCommand(value))
            return disk_.begin(value);
        if (value == 'F')
        {
            sdFilename_.clear();
            return true;
        }
        if (!sdImage_ || (sdFilename_ != "FLEX.DSK" && sdFilename_ != "/FLEX.DSK"))
            return false;

        auto mode = std::ios::binary;
        switch (value)
        {
        case 'R': case 'S': mode |= std::ios::in; break;
        case 'W': mode |= std::ios::out | std::ios::trunc; break;
        case 'A': mode |= std::ios::out | std::ios::app; break;
        default: return false;
        }
        if (!sdFile_.is_open())
        {
            sdFile_.clear();
            sdFile_.open(*sdImage_, mode);
        }
        if (value == 'S' && sdFile_)
        {
            sdFile_.seekg(0, std::ios::end);
            const std::streamoff size = sdFile_.tellg();
            if (size < 0 || size > std::numeric_limits<uint32_t>::max())
            {
                sdFile_.close();
                return false;
            }
            sdSize_ = static_cast<uint32_t>(size);
            sdSizeByte_ = 0;
        }
        return bool(sdFile_);
    }
    if (i2c_disk::isCommand(sdCommand_))
        return disk_.write(value);
    if (sdCommand_ == 'F')
    {
        if (sdFilename_.size() == 12)
            return false;
        sdFilename_ += static_cast<char>(std::toupper(value));
        return true;
    }
    if (sdCommand_ == 'W' || sdCommand_ == 'A')
        return sdFile_.is_open() && bool(sdFile_.put(static_cast<char>(value)));
    return false;
}

uint8_t I2c::readSd()
{
    if (i2c_disk::isCommand(sdCommand_))
        return disk_.read();
    if (sdCommand_ == 'R')
        return static_cast<uint8_t>(sdFile_.get());
    if (sdCommand_ == 'S' && sdFile_.is_open() && sdSizeByte_ < 4)
        return (sdSize_ >> (8 * (3 - sdSizeByte_++))) & 0xff;
    return 0;
}

void I2c::scanImages()
{
    sdImages_.clear();
    std::set<std::string> ambiguous;
    if (sdDirectory_)
    {
        std::error_code error;
        for (std::filesystem::directory_iterator it(*sdDirectory_, error), end;
             it != end && !error; it.increment(error))
        {
            std::error_code entryError;
            if (!std::filesystem::is_regular_file(it->symlink_status(entryError)))
                continue;
            std::string name = it->path().filename().string();
            if (!i2c_disk::validName(name.c_str()))
                continue;
            for (auto &c : name)
                c = i2c_disk::upper(c);
            if (!sdImages_.emplace(name, it->path()).second)
                ambiguous.insert(name);
        }
        for (const auto &name : ambiguous)
            sdImages_.erase(name);
    }
    if (sdImage_)
        sdImages_["FLEX.DSK"] = *sdImage_;
}

const std::filesystem::path *I2c::findImage(const char *name) const
{
    const auto it = sdImages_.find(name);
    return it == sdImages_.end() ? nullptr : &it->second;
}

bool I2c::ready(const char *name) const
{
    std::error_code error;
    const auto path = findImage(name);
    return path && std::filesystem::file_size(*path, error) == i2c_disk::ImageBytes && !error;
}

bool I2c::mountable(const char *name)
{
    scanImages();
    return validImage(name);
}

bool I2c::validImage(const char *name) const
{
    if (!ready(name))
        return false;
    std::fstream file(*findImage(name), std::ios::binary | std::ios::in | std::ios::out);
    return file.seekg(2 * i2c_disk::SectorBytes + 38) &&
           file.get() == i2c_disk::Tracks - 1 && file.get() == i2c_disk::SectorsPerTrack;
}

bool I2c::list(bool first, char *name)
{
    if (first)
    {
        scanImages();
        sdListing_.clear();
        sdListIndex_ = 0;
        for (const auto &[candidate, path] : sdImages_)
            if (validImage(candidate.c_str()))
                sdListing_.push_back(candidate);
    }
    if (sdListIndex_ < sdListing_.size())
        std::strcpy(name, sdListing_[sdListIndex_++].c_str());
    return sdImage_.has_value() || sdDirectory_.has_value();
}

bool I2c::read(const char *name, uint32_t offset, uint8_t *buffer)
{
    if (!ready(name))
        return false;
    std::ifstream file(*findImage(name), std::ios::binary);
    return bool(file.seekg(offset).read(reinterpret_cast<char *>(buffer), i2c_disk::SectorBytes));
}

bool I2c::write(const char *name, uint32_t offset, const uint8_t *buffer)
{
    if (!ready(name))
        return false;
    std::fstream file(*findImage(name), std::ios::binary | std::ios::in | std::ios::out);
    file.seekp(offset).write(reinterpret_cast<const char *>(buffer), i2c_disk::SectorBytes);
    file.close();
    return bool(file);
}
