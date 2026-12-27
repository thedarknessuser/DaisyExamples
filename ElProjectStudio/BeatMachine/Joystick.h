#ifndef JOYSTICK_H
#define JOYSTICK_H

#include "daisy_seed.h"

using namespace daisy;
using namespace daisy::seed;

class Joystick {
    public:
        void Init(DaisySeed* hw, float sr, int adc_x, int adc_y, Pin d);
        void Process();
        
        float getXPos();
        float getYPos();
        
        bool leftFlicked();
        bool rightFlicked();
        bool topFlicked();
        bool bottomFlicked();
        bool buttonPressed();
    private:
        DaisySeed* hw;
        float sr;
        float xBuffer[64];
        float yBuffer[64];
        int counter;
        float maX; // Stands for moving average x. Value between -1 and 1
        float maY;

        bool leftDebounce;
        bool rightDebounce;
        bool topDebounce;
        bool bottomDebounce;
        bool flickedLeft;
        bool flickedRight;
        bool flickedTop;
        bool flickedBottom;

        AnalogControl control_x;
        AnalogControl control_y;
        Parameter parameter_x;
        Parameter parameter_y;
        Switch button;

};

#endif