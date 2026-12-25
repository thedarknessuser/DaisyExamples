#include "daisy_seed.h"
#include "daisysp.h"
#include "Monitor.h"
#include "Storage.h"

using namespace daisy;
using namespace daisy::seed;

I2CHandle::Result Monitor::Init() {
    this->i2c1_config.periph = I2CHandle::Config::Peripheral::I2C_1;
    this->i2c1_config.mode = I2CHandle::Config::Mode::I2C_MASTER;
    this->i2c1_config.speed = I2CHandle::Config::Speed::I2C_100KHZ;
    this->i2c1_config.pin_config.scl = seed::D11;
    this->i2c1_config.pin_config.sda = seed::D12;
    this->address = 0x3C;
    
    if (i2c1_handle.Init(i2c1_config) == I2CHandle::Result::ERR) { // Return error if we do not init
        return I2CHandle::Result::ERR;
    }

    this->clearScreen();

    uint8_t init_buffer[] =
    {   
        0x8D, 0x14, // Enable internal charge pump
        0xA6,       // Normal (not inverted) display
        0xAF,       // Display ON

        // 0xD5, 0x80, // Clock divide ratio
        // 0xA8, 0x1F, // Multiplex ratio: 32 rows
        // 0xD3, 0x00, // Display offset
        // 0x40,       // Start line

        // 0x20, 0x00, // Horizontal addressing mode

        // 0xA1,       // Segment remapping
        // 0xC8,       // COM scan direction
        // 0xDA, 0x02, // COM pin configuration

        0xA4       // Update display
    };

    return this->sendCommands(init_buffer, sizeof(init_buffer));
}
I2CHandle::Result Monitor::clearScreen() {
    uint8_t command_buffer[] = {
        0x20, 0x00, // Set addresing mode to horizontal
        0x21, 0x00, 0x40, // Set column range
        0x22, 0x00, 0x04 // Set page range 
    }; // NOTE: Something breaks when I set the column range to be the full 0-128. Look into why that is happening.

    uint8_t data_buffer[256] = {0};
    
    this->sendCommands(command_buffer, sizeof(command_buffer));
    this->sendData(data_buffer, sizeof(data_buffer));

    return I2CHandle::Result::OK;
}
I2CHandle::Result Monitor::printString(char* str, int x, int y) {
    return I2CHandle::Result::ERR;
}

I2CHandle::Result Monitor::sendCommands(uint8_t* data, int data_len) {
    uint8_t bytes[data_len + 1] = {0};
    bytes[0] = 0x00;
    memcpy(&bytes[1], data, data_len);
    return this->writeBytes(bytes, sizeof(bytes));
}
I2CHandle::Result Monitor::sendData(uint8_t* data, int data_len) {
    uint8_t bytes[data_len + 1] = {0};
    bytes[0] = 0x40;
    memcpy(&bytes[1], data, data_len);
    return this->writeBytes(bytes, sizeof(bytes));
}
I2CHandle::Result Monitor::writeBytes(unsigned char* bytes, int bytes_len) {
    I2CHandle::Result result = this->i2c1_handle.TransmitBlocking(
        this->address,
        bytes,
        bytes_len,
        1000
    );
    return result;
}