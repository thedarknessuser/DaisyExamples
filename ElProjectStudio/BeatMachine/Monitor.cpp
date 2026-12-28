#include "daisy_seed.h"
#include "Monitor.h"
#include "Storage.h"

using namespace daisy;
using namespace daisy::seed;

I2CHandle::Result Monitor::Init(DaisySeed* hw) {
    this->i2c1_config.periph = I2CHandle::Config::Peripheral::I2C_1;
    this->i2c1_config.mode = I2CHandle::Config::Mode::I2C_MASTER;
    this->i2c1_config.speed = I2CHandle::Config::Speed::I2C_400KHZ;
    this->i2c1_config.pin_config.scl = seed::D11;
    this->i2c1_config.pin_config.sda = seed::D12;
    this->address = 0x3C;

    this->hw = hw;
    
    if (i2c1_handle.Init(i2c1_config) == I2CHandle::Result::ERR) { // Return error if we do not init
        return I2CHandle::Result::ERR;
    }

    if (this->clearScreen() == I2CHandle::Result::ERR) {
        return I2CHandle::Result::ERR;
    }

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
        0x21, 0x00, 0x7F, // Set column range
        0x22, 0x00, 0x07 // Set page range 
    };

    uint8_t data_buffer[1024] = {0};
    // memset(data_buffer, 0x00, sizeof(data_buffer)); // Only using 4 bits per page column. In this case even numbered bits determine the light. 0b01010101
    
    if (this->sendCommands(command_buffer, sizeof(command_buffer)) == I2CHandle::Result::ERR) {
        return I2CHandle::Result::ERR;
    }

    return this->sendData(data_buffer, sizeof(data_buffer));
}
I2CHandle::Result Monitor::printString(const char* str, int x, int y) {
    x %= 8;
    y %= 2;

    int itr = 0;
    while (str[itr]) {
        // Step 1: Calculate the start and end column for this character.
        int start = (x + itr) * 14;
        int end = start + 11;

        if (start > 0x7F || end > 0x7F) {
            return I2CHandle::Result::ERR; 
        }

        uint8_t command_buffer[8] = {0};
        command_buffer[0] = 0x20; // Set addresing mode to horizontal
        command_buffer[1] = 0x00;
        command_buffer[2] = 0x21; // Set column range
        command_buffer[3] = start; // Start column based on user input
        command_buffer[4] = end; // End column is based on user input.
        command_buffer[5] = 0x22; // Set page range
        command_buffer[6] = y * 4; // Lower range based on user input
        command_buffer[7] = command_buffer[6] + 3; // Upper range fixed offset from lower range
        
        if (this->sendCommands(command_buffer, sizeof(command_buffer)) == I2CHandle::Result::ERR) {
            return I2CHandle::Result::ERR;
        }

        uint8_t data_buffer[48] = {0};
        // memset(data_buffer, 0b01010101, sizeof(data_buffer)); // Only using 4 bits per page column. In this case even numbered bits determine the light. 0b01010101
        
        int ascii_address = str[itr] * 48;
        // Iterate page by page and bitmap column by bitmap column
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 6; j++) {
                uint8_t b1 = fontdata_6x8[ascii_address + (i * 12) + j];
                uint8_t b2 = fontdata_6x8[ascii_address + (i * 12) + j + 6];

                uint8_t result = (b1 << 0) | (b1 << 2) | (b2 << 4) | (b2 << 6);
                // Write an indentical result to two adjacent bytes
                data_buffer[(((i * 6) + j) * 2)] = result;
                data_buffer[(((i * 6) + j) * 2) + 1] = result;
            }
        }

        if (this->sendData(data_buffer, sizeof(data_buffer)) == I2CHandle::Result::ERR) {
            return I2CHandle::Result::ERR;
        }
        
        itr += 1;
    }
    
    return I2CHandle::Result::OK;
}
I2CHandle::Result Monitor::displaySplash(const unsigned char* bitmap4096, const unsigned char* bitmap1536, uint8_t scroll) {
    scroll %= 128;
    
    uint8_t command_buffer[] = {
        0x20, 0x00, // Set addresing mode to horizontal
        0x21, 0x00, 0x7F, // Set column range
        0x22, 0x00, 0x07 // Set page range 
    };

    if (this->sendCommands(command_buffer, sizeof(command_buffer)) == I2CHandle::Result::ERR) {
        return I2CHandle::Result::ERR;
    }

    uint8_t data_buffer[1024] = {0};

    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 128; j++) {
            uint8_t b1 = bitmap4096[(i * 512) + j];
            uint8_t b2 = bitmap4096[(i * 512) + j + 128];
            uint8_t b3 = bitmap4096[(i * 512) + j + 256];
            uint8_t b4 = bitmap4096[(i * 512) + j + 384];

            uint8_t result = (b1 << 0) | (b2 << 2) | (b3 << 4) | (b4 << 6);
            data_buffer[(i * 128) + ((j + scroll) % 128)] = result;
        }
    }

    if (bitmap1536 != NULL) {     
        for (int i = 0; i < 6; i++) {
            for (int j = 0; j < 64; j++) {
                uint8_t b1 = bitmap1536[(i * 256) + j];
                uint8_t b2 = bitmap1536[(i * 256) + j + 64];
                uint8_t b3 = bitmap1536[(i * 256) + j + 128];
                uint8_t b4 = bitmap1536[(i * 256) + j + 192];

                uint8_t result = (b1 << 0) | (b2 << 2) | (b3 << 4) | (b4 << 6);
                data_buffer[((i + 1) * 128) + j + 32] = result;
            }
        }
    }

    return this->sendData(data_buffer, sizeof(data_buffer));
}
I2CHandle::Result Monitor::displayLogo(const unsigned char* bitmap1536) {
    uint8_t command_buffer[] = {
        0x20, 0x00, // Set addresing mode to horizontal
        0x21, 0x20, 0x5F, // Set column range
        0x22, 0x01, 0x06 // Set page range 
    };

    if (this->sendCommands(command_buffer, sizeof(command_buffer)) == I2CHandle::Result::ERR) {
        return I2CHandle::Result::ERR;
    }

    uint8_t data_buffer[384] = {0};

    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 64; j++) {
            uint8_t b1 = bitmap1536[(i * 256) + j];
            uint8_t b2 = bitmap1536[(i * 256) + j + 64];
            uint8_t b3 = bitmap1536[(i * 256) + j + 128];
            uint8_t b4 = bitmap1536[(i * 256) + j + 192];

            uint8_t result = (b1 << 0) | (b2 << 2) | (b3 << 4) | (b4 << 6);
            data_buffer[(i * 64) + j] = result;
        }
    }

    return this->sendData(data_buffer, sizeof(data_buffer));
}
I2CHandle::Result Monitor::setHardwareScroll(bool scroll) {
    // 0x26, 0x00, 0x00, 0b101, 0x07, 0x00, 0xFF, 0x2F // Set scroll
    if (scroll == true) {
        uint8_t command_buffer[] = {
            0x27, // Horizontal scroll command
            0x00, // Dummy byte
            0x00, // Start page
            0b001, // Rate
            0x07, // End page
            0x00, // Dummy byte
            0xFF, // Dummy byte
            0x2F // Iniate scroll command 
        };
        return this->sendCommands(command_buffer, sizeof(command_buffer));
    } else {
        uint8_t command_buffer[] = {
            0x2E
        };
        return this->sendCommands(command_buffer, sizeof(command_buffer));
    }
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