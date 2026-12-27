#ifndef MONITOR_H
#define MONITOR_H

#include "daisy_seed.h"

using namespace daisy;
using namespace daisy::seed;

class Monitor {
    public:
        I2CHandle::Result Init(DaisySeed* hw);
        I2CHandle::Result clearScreen();
        I2CHandle::Result printString(const char* str, int x, int y);
        I2CHandle::Result displaySplash(const unsigned char* bitmap4096);
        I2CHandle::Result setScroll(bool scroll);
    private:
        I2CHandle::Config i2c1_config;
        I2CHandle i2c1_handle;
        uint8_t address;

        DaisySeed* hw;

        I2CHandle::Result sendCommands(unsigned char* commands, int commands_len);
        I2CHandle::Result sendData(unsigned char* data, int data_len);
        I2CHandle::Result writeBytes(unsigned char* data, int data_len);

};

#endif