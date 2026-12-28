#include "daisy_seed.h"
#include "AnalogHardware.h"

#define THRESHOLD 0.4f

using namespace daisy;
using namespace daisy::seed;

void Joystick::Init(float sr, uint16_t* adc_x, uint16_t* adc_y, Pin d) {
    this->sr = sr;
    memset(xBuffer, 0, sizeof(xBuffer));
    memset(yBuffer, 0, sizeof(yBuffer));
    this->counter = 0;
    this->maX = 0.0f;
    this->maY = 0.0f;

    this->leftDebounce = false;
    this->rightDebounce = false;
    this->topDebounce = false;
    this->bottomDebounce = false;
    this->flickedLeft = false;
    this->flickedRight = false;
    this->flickedTop = false;
    this->flickedBottom = false;
    
    this->control_x.Init(adc_x, sr);
    this->control_y.Init(adc_y, sr);
    this->parameter_x.Init(control_x, -1.0f, 1.0f, Parameter::LINEAR);
    this->parameter_y.Init(control_y, -1.0f, 1.0f, Parameter::LINEAR);
    this->button.Init(d, sr);
}
void Joystick::Process() {
    // Update sensor values
    this->parameter_x.Process();
    this->parameter_y.Process();
    
    this->lastFrameButtonState = this->button.Pressed(); // This is done so held counter doesn't reset until the frame after falling edge
    this->button.Debounce();
    if (this->lastFrameButtonState) {
        this->buttonHeldCounter += 1;
    } else {
        this->buttonHeldCounter = 0;
    }
    
    // Update our buffer for the moving average filter
    int newValueThreshold = static_cast<int>(this->sr / (10 * 64)); 
    if (this->counter % newValueThreshold == 0) {
        // Update values if we are on a update frame
        this->xBuffer[counter / newValueThreshold] = this->parameter_x.Value();
        this->yBuffer[counter / newValueThreshold] = this->parameter_y.Value();

        // Compute moving average values
        float xSum = 0.0;
        float ySum = 0.0;

        for (int i = 0; i < 64; i++) {
            xSum += xBuffer[i];
            ySum += yBuffer[i];
        }

        this->maX = xSum / 64.0f;
        this->maY = ySum / 64.0f;
    }
    
    // Compute flick directions

    bool leftCondition = this->maX < -THRESHOLD;
    bool rightCondition = this->maX > THRESHOLD;
    bool topCondition = this->maY < -THRESHOLD;
    bool bottomCondition = this->maY > THRESHOLD;

    this->flickedLeft = false;
    this->flickedRight = false;
    this->flickedTop = false;
    this->flickedBottom = false;

    if (!this->leftDebounce && leftCondition)
        this->flickedLeft = true;
    if (!this->rightDebounce && rightCondition)
        this->flickedRight = true;
    if (!this->topDebounce && topCondition)
        this->flickedTop = true;
    if (!this->bottomDebounce && bottomCondition)
        this->flickedBottom = true;

    this->leftDebounce = leftCondition;
    this->rightDebounce = rightCondition;
    this->topDebounce = topCondition;
    this->bottomDebounce = bottomCondition;

    // Update and mod counter
    
    this->counter += 1;
    this->counter %= static_cast<int>(this->sr / 10);
}

float Joystick::getXPos() {
    return this->maX;
}
float Joystick::getYPos() {
    return this->maY;
}
bool Joystick::buttonReleased() {
    return !this->button.Pressed() && this->lastFrameButtonState;
}
bool Joystick::buttonHeld() {
    return this->button.Pressed();
}
float Joystick::getButtonHeldTime() {
    return static_cast<float>(this->buttonHeldCounter) / this->sr;
}

bool Joystick::leftFlicked() {
    return this->flickedLeft;
}
bool Joystick::rightFlicked() {
    return this->flickedRight;
}
bool Joystick::topFlicked() {
    return this->flickedTop;
}
bool Joystick::bottomFlicked() {
    return this->flickedBottom;
}

void Slider::Init(float sr, uint16_t* adc_x, float min, float max) {
    this->sr = sr;
    memset(xBuffer, 0, sizeof(xBuffer));
    this->counter = 0;
    this->maX = 0.0f;
    
    this->control_x.Init(adc_x, sr);
    this->parameter_x.Init(control_x, min, max, Parameter::LINEAR);
}
float Slider::Process() {
    // Update sensor values
    this->parameter_x.Process();
    
    // Update our buffer for the moving average filter
    int newValueThreshold = static_cast<int>(this->sr / (5 * 64)); 
    if (this->counter % newValueThreshold == 0) {
        // Update values if we are on a update frame
        this->xBuffer[counter / newValueThreshold] = this->parameter_x.Value();

        // Compute moving average values
        float xSum = 0.0;

        for (int i = 0; i < 64; i++) {
            xSum += xBuffer[i];
        }

        this->maX = xSum / 64.0f;
    }

    // Update and mod counter
    this->counter += 1;
    this->counter %= static_cast<int>(this->sr / 5);

    return this->maX;
}
float Slider::Value() {
    return this->maX;
}