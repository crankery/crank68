/* I2C SC-Card Module - see http://www.technoblogy.com/show?1LJI

   David Johnson-Davies - www.technoblogy.com - 7th July 2022
   ATtiny1614 @ 20MHz (internal clock; BOD disabled)

   CC BY 4.0
   Licensed under a Creative Commons Attribution 4.0 International license:
   http://creativecommons.org/licenses/by/4.0/

   C68 adaptation: discrete active-low SD read and write LEDs on PA5 and PA6.
*/

#include <SD.h>
#include "disk_commands.h"

SdFile myFile;

// LEDs **********************************************

constexpr uint8_t ReadLed = PIN5_bm;  // PA5, LED A
constexpr uint8_t WriteLed = PIN6_bm; // PA6, LED B
constexpr uint8_t ActivityLeds = ReadLed | WriteLed;

void SetActivity(uint8_t active)
{
    PORTA.OUTSET = ActivityLeds & ~active;
    PORTA.OUTCLR = active;
}

// Use the low-level SD API so the last write byte can report sync failure.
class CardStorage
{
public:
    bool begin()
    {
        return card.init(SPI_HALF_SPEED, PIN_PA4) && volume.init(&card) &&
               root.openRoot(&volume);
    }

    bool open(SdFile &file, const char *name, uint8_t mode)
    {
        if (*name == '/')
            ++name;
        return root.isOpen() && file.open(&root, name, mode) && file.isFile();
    }

    bool ready(const char *name)
    {
        SdFile file;
        return open(file, name, O_RDWR) && file.fileSize() == i2c_disk::ImageBytes;
    }

    bool mountable(const char *name)
    {
        SdFile file;
        return open(file, name, O_RDWR) && file.fileSize() == i2c_disk::ImageBytes &&
               file.seekSet(2 * i2c_disk::SectorBytes + 38) &&
               file.read() == i2c_disk::Tracks - 1 && file.read() == i2c_disk::SectorsPerTrack;
    }

    bool list(bool first, char *name)
    {
        if (!root.isOpen())
            return false;
        if (first)
        {
            if (catalog.isOpen())
                catalog.rewind();
            else if (!catalog.openRoot(&volume))
                return false;
        }
        if (!catalog.isOpen())
            return true;
        dir_t entry;
        int8_t result;
        while ((result = catalog.readDir(&entry)) > 0)
        {
            if (!DIR_IS_FILE(&entry) || entry.fileSize != i2c_disk::ImageBytes)
                continue;
            char candidate[i2c_disk::NameBytes]{};
            SdFile::dirName(entry, candidate);
            if (i2c_disk::validName(candidate) && mountable(candidate))
            {
                memcpy(name, candidate, sizeof(candidate));
                return true;
            }
        }
        catalog.close();
        return result == 0;
    }

    bool read(const char *name, uint32_t offset, uint8_t *data)
    {
        SetActivity(ReadLed);
        SdFile file;
        const bool ok = open(file, name, O_READ) && file.fileSize() == i2c_disk::ImageBytes &&
                        file.seekSet(offset) && file.read(data, i2c_disk::SectorBytes) == i2c_disk::SectorBytes;
        SetActivity(0);
        return ok;
    }

    bool write(const char *name, uint32_t offset, const uint8_t *data)
    {
        SetActivity(WriteLed);
        SdFile file;
        const bool ok = open(file, name, O_RDWR) && file.fileSize() == i2c_disk::ImageBytes &&
                        file.seekSet(offset) && file.write(data, i2c_disk::SectorBytes) == i2c_disk::SectorBytes &&
                        file.close();
        SetActivity(0);
        return ok;
    }

private:
    Sd2Card card;
    SdVolume volume;
    SdFile root, catalog;
};

CardStorage storage;
i2c_disk::Commands<CardStorage> disk(storage);

// I2C Interface **********************************************

const int Namelength = 13;
char Filename[Namelength];
static union
{
    unsigned long Filesize;
    uint8_t Filebytes[4];
};

const int MyAddress = 0x55;

// TWI setup **********************************************

void I2CSetup()
{
    TWI0.CTRLA = 0;              // Default timings
    TWI0.SADDR = MyAddress << 1; // Bottom bit is R/W bit
    // Latch address/data/STOP events for polling. SD calls can use timer interrupts.
    TWI0.SCTRLA = TWI_PIEN_bm | TWI_ENABLE_bm;
}

// Functions to handle each of the cases **********************************************

int command = 0;           // Currently active command
int ch = 0, ptr = 0;       // Filename and size pointers
boolean checknack = false; // Don't check Host NACK first time

boolean AddressHostRead()
{
    checknack = false;
    return true;
}

boolean AddressHostWrite()
{
    command = 0;
    ch = 0;
    ptr = 0; // Reset these on writing
    return true;
}

void DataHostRead()
{
    if (i2c_disk::isCommand(command))
    {
        TWI0.SDATA = disk.read();
    }
    else if (command == 'R')
    {
        TWI0.SDATA = myFile.read(); // Host read operation
    }
    else if (command == 'S')
    {
        if (ptr < 4)
        {
            if (ptr == 0)
                Filesize = myFile.isOpen() ? myFile.fileSize() : 0;
            TWI0.SDATA = Filebytes[3 - ptr]; // MSB first
            ptr++;
        }
        else
            TWI0.SDATA = 0; // Host read too many bytes
    }
    else
        TWI0.SDATA = 0; // Read in other situations
}

boolean DataHostWrite()
{
    if (command == 0)
    { // No command in progress
        command = TWI0.SDATA;
        if (i2c_disk::isCommand(command))
            return disk.begin(command);
        if (!myFile.isOpen() && (command != 'F'))
        {
            if (command == 'W')
            {
                SetActivity(WriteLed);
                storage.open(myFile, Filename, O_RDWR | O_CREAT | O_TRUNC);
            }
            else if (command == 'R' || command == 'S')
            {
                SetActivity(ReadLed);
                storage.open(myFile, Filename, O_READ);
            }
            else if (command == 'A')
            {
                SetActivity(WriteLed);
                storage.open(myFile, Filename, O_RDWR | O_CREAT | O_APPEND);
            }
            if (!myFile.isOpen())
                SetActivity(0);
            return myFile.isOpen();
        }
        else
        {
            return true;
        }
    }
    else if (i2c_disk::isCommand(command))
    {
        return disk.write(TWI0.SDATA);
    }
    else if (command == 'F')
    { // Read filename
        if (ch < Namelength - 1)
        {
            Filename[ch++] = TWI0.SDATA;
            Filename[ch] = 0;
            return true;
        }
        else
        { // Filename too long
            return false;
        }
    }
    else if (command == 'W' || command == 'A')
    {
        return myFile.isOpen() && myFile.write(TWI0.SDATA) == 1;
    }
    return false;
}

void Stop()
{
    if (command == 'W' || command == 'R' || command == 'A' || command == 'S')
    {
        myFile.close();
        SetActivity(0);
    }
}

void SendResponse(boolean succeed)
{
    if (succeed)
    {
        TWI0.SCTRLB = TWI_ACKACT_ACK_gc | TWI_SCMD_RESPONSE_gc; // Send ACK
    }
    else
    {
        TWI0.SCTRLB = TWI_ACKACT_NACK_gc | TWI_SCMD_RESPONSE_gc; // Send NACK
    }
}

// Poll TWI with timer interrupts still running during SD access.
void ServiceTwi()
{
    boolean succeed;

    // Address interrupt:
    if ((TWI0.SSTATUS & TWI_APIF_bm) && (TWI0.SSTATUS & TWI_AP_bm))
    {
        if (TWI0.SSTATUS & TWI_DIR_bm)
        { // Host reading from client
            succeed = AddressHostRead();
        }
        else
        {
            succeed = AddressHostWrite(); // Host writing to client
        }
        SendResponse(succeed);
        return;
    }

    // Data interrupt:
    if (TWI0.SSTATUS & TWI_DIF_bm)
    {
        if (TWI0.SSTATUS & TWI_DIR_bm)
        { // Host reading from client
            if ((TWI0.SSTATUS & TWI_RXACK_bm) && checknack)
            {
                checknack = false;
            }
            else
            {
                DataHostRead();
                checknack = true;
            }
            TWI0.SCTRLB = TWI_SCMD_RESPONSE_gc; // No ACK/NACK needed
        }
        else
        { // Host writing to client
            succeed = DataHostWrite();
            SendResponse(succeed);
        }
        return;
    }

    // Stop interrupt:
    if ((TWI0.SSTATUS & TWI_APIF_bm) && (!(TWI0.SSTATUS & TWI_AP_bm)))
    {
        Stop();
        TWI0.SCTRLB = TWI_SCMD_COMPTRANS_gc; // Complete transaction
        return;
    }
}

// Setup **********************************************

void setup(void)
{
    PORTA.OUTSET = ActivityLeds; // Set both latches high before enabling outputs.
    PORTA.DIRSET = ActivityLeds;
    storage.begin();
    I2CSetup();
}

void loop(void)
{
    ServiceTwi();
}
