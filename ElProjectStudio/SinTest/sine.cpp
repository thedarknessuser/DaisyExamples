#include "daisy_seed.h"
#include "daisysp.h"

using namespace daisy;
using namespace daisy::seed;
using namespace daisysp;

DaisySeed hw;
Oscillator osc;
Switch button;
float sample_rate;

void MyCallback(AudioHandle::InputBuffer in,
                AudioHandle::OutputBuffer out,
                size_t size)
{
    for (size_t i = 0; i < size; i++)
    {
        // The oscillator's Process function synthesizes, and
        // returns the next sample.
        float sine_signal = osc.Process();
        out[0][i] = sine_signal;
        out[1][i] = sine_signal;
    }
}

int main(void)
{
    hw.Init();
    sample_rate = hw.AudioSampleRate();
    // We initialize the oscillator with the sample rate of the hardware
    // this ensures that the frequency of the Oscillator will be accurate.
    osc.Init(sample_rate);
    osc.SetFreq(880.0f);
    hw.StartLog();
    hw.PrintLine("Hello World!!!");
    hw.StartAudio(MyCallback);

    button.Init(D0, sample_rate, Switch::Type::TYPE_MOMENTARY, Switch::Polarity::POLARITY_NORMAL, GPIO::Pull::PULLUP);

    while(1) {
        button.Debounce();
        if (button.RisingEdge()) {
            hw.PrintLine("Fire");
        }
    }
}