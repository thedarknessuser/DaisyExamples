#ifndef ANALOGHARDWARE_H
#define ANALOGHARDWARE_H

#include "daisy_seed.h"

using namespace daisy;
using namespace daisy::seed;

class Joystick {
    public:
        void Init(float sr, uint16_t* adc_x, uint16_t* adc_y, Pin d);
        void Process();
        
        float getXPos();
        float getYPos();
        bool buttonReleased();
        bool buttonHeld();
        float getButtonHeldTime();
        
        bool leftFlicked();
        bool rightFlicked();
        bool topFlicked();
        bool bottomFlicked();
    private:
        float sr;
        float xBuffer[64];
        float yBuffer[64];
        int counter;
        float maX; // Stands for moving average x. Value between -1 and 1
        float maY;
        int buttonHeldCounter;
        bool lastFrameButtonState;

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

class Slider {
    public:
        void Init(float sr, uint16_t* adc_x, float min, float max);
        float Process();
        float Value();
    private:
        float sr;
        float xBuffer[64];
        int counter;
        float maX; // Stands for moving average x. Value between min and max

        AnalogControl control_x;
        Parameter parameter_x;
};

#endif