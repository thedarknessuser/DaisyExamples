#include "daisy_seed.h"
#include "Storage.h"
#include "AudioLib.h"
#include "Monitor.h"
#include "AnalogHardware.h"

#define HOLDTHRES 0.3f

using namespace daisy;
using namespace daisy::seed;

DaisySeed hw;

const int num_adc_channels = 3;
AdcChannelConfig adc_config[num_adc_channels];

PolySampler polySampler;
BeatMachine beatMachine;
Monitor monitor;
bool displayTrigger;
Joystick joystick;
Slider slider;

void AudioCallback(AudioHandle::InterleavingInputBuffer in, AudioHandle::InterleavingOutputBuffer out, size_t size) {    
    for (size_t i = 0; i < size; i += 2) {
        // Update joystick
        joystick.Process();
        slider.Process();
        
        // Update beat machine
        if (joystick.getButtonHeldTime() < HOLDTHRES) {
            beatMachine.setBeatsPerMinute(slider.Value());
        } else {
            // update volume
            polySampler.setAmp(slider.Value() / 30.0f);
        }
        
        if (joystick.leftFlicked() && !joystick.buttonHeld())
            beatMachine.setBeatsPerMesaure(beatMachine.getBeatsPerMeasure() - 1);
        if (joystick.rightFlicked() && !joystick.buttonHeld())
            beatMachine.setBeatsPerMesaure(beatMachine.getBeatsPerMeasure() + 1);
        if (joystick.bottomFlicked() && !joystick.buttonHeld()) {
            int subDivison = beatMachine.getSubDivison();
            int change = (subDivison == 8 || subDivison == 6) ? 2 : 1;
            beatMachine.setSubDivsion(subDivison - change);
        }
        if (joystick.topFlicked() && !joystick.buttonHeld()) {
            int subDivison = beatMachine.getSubDivison();
            int change = (subDivison == 4 || subDivison == 6) ? 2 : 1;
            beatMachine.setSubDivsion(subDivison + change);
        }
        if (joystick.buttonReleased() && joystick.getButtonHeldTime() < HOLDTHRES) {
            beatMachine.setActive(!beatMachine.getActive());
            displayTrigger = true;
        }
        beatMachine.Process();

        float sample = polySampler.Process();
        out[i] = sample;
        out[i + 1] = sample;
    }
}

int main(void) {
    hw.Init();
    hw.SetAudioBlockSize(2);
    hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_48KHZ);
    float sr = hw.AudioSampleRate(); // By definition, sampling rate is the rate at samples get processed. This means the audiocallback function rate scales inversley with block size.
    hw.StartLog();
    hw.PrintLine("got print confirmation message");

    adc_config[0].InitSingle(A0);
    adc_config[1].InitSingle(A1);
    adc_config[2].InitSingle(A2);
    hw.adc.Init(adc_config, num_adc_channels);
    hw.adc.Start();

    polySampler.Init(sr);
    beatMachine.Init(&polySampler, sr);

    monitor.Init(&hw);
    monitor.displaySplash(SplashBitmap, LogoBitmap, 0);

    joystick.Init(sr, hw.adc.GetPtr(1), hw.adc.GetPtr(2), D0);
    slider.Init(sr, hw.adc.GetPtr(0), 30, 300);

    hw.StartAudio(AudioCallback);

    while (1) {
        // Update display
        if (displayTrigger) { // Handle init step when state changes
            if (beatMachine.getActive()) {
                monitor.clearScreen();
            }
            displayTrigger = false;
        }
        if (beatMachine.getActive()) { // Handles update step depending on state
            int tempo = slider.Value();
            if (joystick.getButtonHeldTime() < HOLDTHRES) {
                const char tempo_str[9] = {'t', 'e', 'm', 'p', 'o', ':', static_cast<char>('0' + (tempo / 100)), static_cast<char>('0' + ((tempo / 10) % 10)), static_cast<char>('0' + (tempo % 10))};
                monitor.printString(tempo_str, 0, 0);
            } else {
                int volume = tempo / 3;
                const char volume_str[9] = {'v', 'o', 'l', ':', static_cast<char>('0' + (volume / 100)), static_cast<char>('0' + ((volume / 10) % 10)), static_cast<char>('0' + (volume % 10)), '%', ' '};
                monitor.printString(volume_str, 0, 0);
            }
            
            char beat_str[9] = {' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '};
            memset(beat_str, 9, beatMachine.getBeatsPerMeasure());
            char frame = ((beatMachine.getCurrentSubdivison() + 1) * 8) / beatMachine.getSubDivison();
            beat_str[beatMachine.getCurrentBeat()] = frame;
            monitor.printString(beat_str, 0, 1);
        } else {
            int scroll = static_cast<int>(polySampler.getTime() * 3) % 128; 
            monitor.displaySplash(SplashBitmap, LogoBitmap, scroll);
        }

        // Print statements
        // int speed = static_cast<int>(tempo_p.Value());
        // int x = static_cast<int>(joystick.getXPos() * 100);
        // int y = static_cast<int>(joystick.getYPos() * 100);
        // hw.PrintLine("tempo: %d, x: %d, y: %d", speed, x, y);
        // hw.PrintLine("%d", static_cast<int>(joystick.getButtonHeldTime() * 100));
    }
}
