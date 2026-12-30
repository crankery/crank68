#include <gtest/gtest.h>

#include <ctime>
#include <filesystem>
#include <iterator>
#include <stdexcept>
#include <unistd.h>

#include "machine/machine.h"

namespace
{
constexpr uint16_t Data = 0xe090, Control = 0xe091;

class I2cTest : public testing::Test
{
protected:
    void SetUp() override
    {
        char directory[] = "/tmp/crank68-i2c-XXXXXX";
        ASSERT_NE(mkdtemp(directory), nullptr);
        directory_ = directory;
    }

    void TearDown() override
    {
        if (!directory_.empty())
        {
            std::error_code error;
            std::filesystem::remove_all(directory_, error);
        }
    }

    std::string writeImage(const char *name, const std::string &bytes)
    {
        const auto path = directory_ / name;
        std::ofstream image(path, std::ios::binary);
        EXPECT_TRUE(image.write(bytes.data(), bytes.size()).good());
        image.close();
        EXPECT_FALSE(image.fail());
        return path.string();
    }

    void initialize()
    {
        machine_.write8(Control, 0x80);
        EXPECT_EQ(machine_.read8(Control), 0x80);
        machine_.write8(Data, 0x30);
        EXPECT_EQ(machine_.read8(Data), 0x30);
        machine_.write8(Control, 0xa0);
        EXPECT_EQ(machine_.read8(Control), 0xa0);
        machine_.write8(Data, 0x1c);
        EXPECT_EQ(machine_.read8(Data), 0x1c);
        machine_.write8(Control, 0xc1);
        EXPECT_EQ(machine_.read8(Control), 0x81);
    }

    void start(uint8_t addressByte, bool repeated = false)
    {
        if (repeated)
            machine_.write8(Control, 0x45);
        machine_.write8(Data, addressByte);
        if (!repeated)
            machine_.write8(Control, 0xc5);
    }

    void send(uint8_t value)
    {
        machine_.write8(Data, value);
        EXPECT_EQ(machine_.read8(Control), 0);
    }

    void stop() { machine_.write8(Control, 0xc3); }

    std::vector<uint8_t> readBytes(uint8_t addressByte, unsigned count, bool repeated)
    {
        start(addressByte, repeated);
        EXPECT_EQ(machine_.read8(Control), 0);
        std::vector<uint8_t> bytes;
        // The controller pipelines reception and retains the last byte on STOP.
        for (unsigned i = 0; i <= count; ++i)
        {
            EXPECT_EQ(machine_.read8(Control), i == count ? 0x08 : 0);
            if (i + 1 == count)
                machine_.write8(Control, 0x40);
            if (i == count)
                stop();
            const auto byte = machine_.read8(Data);
            if (i == 0)
                EXPECT_EQ(byte, addressByte);
            else
                bytes.push_back(byte);
        }
        EXPECT_EQ(machine_.read8(Control), 0x81);
        return bytes;
    }

    void selectSdFile(std::string_view filename)
    {
        start(0xaa);
        EXPECT_EQ(machine_.read8(Control), 0);
        send('F');
        for (auto byte : filename)
            send(byte);
        stop();
    }

    Machine machine_ = Machine::create_default();
    std::filesystem::path directory_;
};
}

TEST_F(I2cTest, EepromsUseIndependentAddressesAndWrapWithinAChip)
{
    std::string first(65536, '\x11');
    first.back() = '\x22';
    const auto chip0 = writeImage("chip0.bin", first);
    const auto chip1 = writeImage("chip1.bin", std::string(65536, '\x33'));
    EXPECT_EQ(machine_.read8(Data), 0xff);
    EXPECT_EQ(machine_.read8(Control), 0xff);
    machine_.memory_io_->attachI2c({chip0, chip1}, std::nullopt);
    EXPECT_EQ(machine_.read8(0xe08f), 0xff);
    EXPECT_EQ(machine_.read8(0xe092), 0xff);
    initialize();

    start(0xa0);
    EXPECT_EQ(machine_.read8(Control), 0);
    send(0xff);
    send(0xff);
    EXPECT_EQ(readBytes(0xa1, 2, true), (std::vector<uint8_t>{0x22, 0x11}));
    EXPECT_EQ(readBytes(0xa3, 1, false), (std::vector<uint8_t>{0x33}));

    start(0xa0);
    send(0xff);
    send(0xff);
    send(0x42);
    stop();
    EXPECT_EQ(readBytes(0xa1, 1, false), (std::vector<uint8_t>{0x22}));
    std::ifstream image(chip0, std::ios::binary);
    EXPECT_EQ(std::string(std::istreambuf_iterator<char>(image), {}), first);

    start(0xa4);
    EXPECT_EQ(machine_.read8(Control), 0x08);
    stop();
    start(0xd2); // No device at $69.
    EXPECT_EQ(machine_.read8(Control), 0x08);
    stop();
    selectSdFile("/FLEX.DSK");
    start(0xaa);
    machine_.write8(Data, 'R');
    EXPECT_EQ(machine_.read8(Control), 0x08);
}

TEST_F(I2cTest, Ds1307SnapshotsTheHostCalendarAndWrapsItsRegisterPointer)
{
    machine_.memory_io_->attachI2c({}, std::nullopt);
    initialize();
    auto readRtc = [&](uint8_t reg, unsigned count)
    {
        start(0xd0);
        EXPECT_EQ(machine_.read8(Control), 0);
        send(reg);
        return readBytes(0xd1, count, true);
    };

    const auto before = std::time(nullptr);
    const auto calendar = readRtc(0, 7);
    const auto after = std::time(nullptr);
    auto bcd = [](unsigned value) { return uint8_t((value / 10) * 16 + value % 10); };
    bool matched = false;
    for (auto instant = before; instant <= after; ++instant)
    {
        std::tm local{};
        ASSERT_NE(localtime_r(&instant, &local), nullptr);
        const std::vector<uint8_t> expected = {
            bcd(local.tm_sec), bcd(local.tm_min), bcd(local.tm_hour),
            uint8_t(local.tm_wday + 1), bcd(local.tm_mday), bcd(local.tm_mon + 1),
            bcd((local.tm_year + 1900) % 100)};
        matched |= calendar == expected;
    }
    EXPECT_TRUE(matched);

    start(0xd0);
    send(7);
    send(0xff);
    send(0xa5);
    stop();
    EXPECT_EQ(readRtc(7, 2), (std::vector<uint8_t>{0x93, 0xa5}));

    start(0xd0);
    send(0x3f);
    send(0x5a);
    send(0xff); // Wraps to seconds, where host-backed clock writes are ignored.
    stop();
    const auto bytes = readRtc(0x3f, 2);
    EXPECT_EQ(bytes[0], 0x5a);
    EXPECT_LE(bytes[1], 0x59);
}

TEST_F(I2cTest, SdBridgeReadsSizesAndPersistsTheSketchWriteCommands)
{
    const auto imagePath = writeImage("card.dsk", "ABC");
    machine_.memory_io_->attachI2c({}, imagePath);
    initialize();

    selectSdFile("OTHER.DSK");
    start(0xaa);
    machine_.write8(Data, 'W');
    EXPECT_EQ(machine_.read8(Control), 0x08);
    stop();
    EXPECT_EQ(std::filesystem::file_size(imagePath), 3);

    selectSdFile("/flex.dsk");
    start(0xaa);
    send('R');
    EXPECT_EQ(readBytes(0xab, 4, true), (std::vector<uint8_t>{'A', 'B', 'C', 0xff}));
    start(0xaa);
    send('S');
    EXPECT_EQ(readBytes(0xab, 4, true), (std::vector<uint8_t>{0, 0, 0, 3}));

    start(0xaa);
    send('W');
    send('X');
    stop();
    EXPECT_EQ(std::filesystem::file_size(imagePath), 1);
    start(0xaa);
    send('A');
    send('Y');
    stop();
    std::ifstream image(imagePath, std::ios::binary);
    EXPECT_EQ(std::string(std::istreambuf_iterator<char>(image), {}), "XY");
}

TEST_F(I2cTest, RejectsInvalidMediaBeforeMappingTheBoard)
{
    const auto small = writeImage("small.bin", "bad");
    EXPECT_THROW(machine_.memory_io_->attachI2c({small}, std::nullopt), std::runtime_error);
    EXPECT_THROW(machine_.memory_io_->attachI2c({}, (directory_ / "missing.dsk").string()),
                 std::runtime_error);
    EXPECT_EQ(machine_.read8(Control), 0xff);
}

TEST_F(I2cTest, BlockWritesRequireACompleteSectorAndPreserveTheImageSize)
{
    const std::string initial(1048576, '\x5a');
    const auto imagePath = writeImage("card.dsk", initial);
    machine_.memory_io_->attachI2c({}, imagePath);
    initialize();
    EXPECT_EQ(machine_.read8(0xe071), 0xff);

    start(0xaa);
    send('I');
    stop();

    start(0xaa);
    send('P');
    send(127);
    send(32);
    send(0x11); // An interrupted transfer must not write any bytes.
    stop();
    {
        std::ifstream image(imagePath, std::ios::binary);
        EXPECT_EQ(std::string(std::istreambuf_iterator<char>(image), {}), initial);
    }

    start(0xaa);
    send('P');
    send(127);
    send(32);
    for (unsigned i = 0; i < 256; ++i)
        send(i);
    stop();

    start(0xaa);
    send('B');
    send(127);
    send(32);
    const auto readback = readBytes(0xab, 256, true);
    ASSERT_EQ(readback.size(), 256);
    for (unsigned i = 0; i < 256; ++i)
        EXPECT_EQ(readback[i], i);
    std::ifstream image(imagePath, std::ios::binary);
    const std::string saved(std::istreambuf_iterator<char>(image), {});
    ASSERT_EQ(saved.size(), initial.size());
    EXPECT_EQ(saved.substr(0, saved.size() - 256), initial.substr(0, initial.size() - 256));
    EXPECT_EQ(saved.substr(saved.size() - 256), std::string(readback.begin(), readback.end()));
}
