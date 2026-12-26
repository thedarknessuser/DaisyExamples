#include "daisy_seed.h"
#include "daisysp.h"
#include "AudioLib.h"
#include "Monitor.h"

using namespace daisy;
using namespace daisy::seed;

DaisySeed hw;

const int num_adc_channels = 1;
AdcChannelConfig adc_config[num_adc_channels];
AnalogControl tempo_knob;
AnalogControl subDivison_knob;
Parameter tempo_p;
Parameter subDivison_p;

PolySampler polySampler;
BeatMachine beatMachine;
Monitor monitor;

void AudioCallback(AudioHandle::InterleavingInputBuffer in, AudioHandle::InterleavingOutputBuffer out, size_t size) {
    for (size_t i = 0; i < size; i += 2) {
        float sample = polySampler.Process();
        out[i] = sample;
        out[i + 1] = sample;
    }
}

int main(void) {
    hw.Init();
    hw.SetAudioBlockSize(4);
    hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_16KHZ);
    hw.StartLog();
    hw.PrintLine("got print confirmation message");

    adc_config[0].InitSingle(A0);
    hw.adc.Init(adc_config, num_adc_channels);
    hw.adc.Start();

    tempo_knob.Init(hw.adc.GetPtr(0), 250);
    tempo_p.Init(tempo_knob, 30, 300, Parameter::LINEAR);
    // subDivison_p.Init(hw.knob2, 1, 8, Parameter::LINEAR);

    // uint8_t buffer[4] = {0x40, 0xFF, 0x81, 0x42};
    // uint8_t buffer[3] = {0x00, 0xAF, 0xA5}; // Turn the display on, then set every pixel to be shining, then refresh the monitor
    
    // uint8_t buffer[] =
    // {
    //     0x00, // Command stream
        
    //     0x8D, 0x14, // Enable internal charge pump
    //     0xA6,       // Normal (not inverted) display
    //     0xAF,        // Display ON

    //     // 0xD5, 0x80, // Clock divide ratio
    //     // 0xA8, 0x1F, // Multiplex ratio: 32 rows
    //     // 0xD3, 0x00, // Display offset
    //     // 0x40,       // Start line

    //     // 0x20, 0x00, // Horizontal addressing mode

    //     // 0xA1,       // Segment remapping
    //     // 0xC8,       // COM scan direction
    //     // 0xDA, 0x02, // COM pin configuration

    //     0xA5       // Write every pixel to be on
    // };
    
    // I2CHandle::Result testResult = i2c1_handle.TransmitBlocking(
    //     0x3C,
    //     buffer,
    //     sizeof(buffer),
    //     1000
    // );

    // if (testResult == I2CHandle::Result::OK) {
    //     hw.PrintLine("did the transfer");
    // } else {
    //     hw.PrintLine("did not do the transfer");
    // }

    beatMachine.Init(&polySampler);
    beatMachine.setActive(true);

    monitor.Init(&hw);
    monitor.printString("tempo:", 0, 0);
    monitor.printString("meter:", 0, 1);

    hw.StartAudio(AudioCallback);

    while (1) {
        // hw.ProcessDigitalControls();

        // Update beat machine
        // // Controls for beats per measure
        // if (hw.button1.RisingEdge()) {
        //     beatMachine.setActive(!beatMachine.getActive());
        // }
        beatMachine.setBeatsPerMinute(tempo_p.Process());
        hw.PrintLine("%d", hw.adc.Get(0));
        // beatMachine.setSubDivsion(subDivison_p.Process());
        // beatMachine.setBeatsPerMesaure(beatMachine.getBeatsPerMeasure() + hw.encoder.Increment());

        beatMachine.Process();

        // Update display
        int tempo = beatMachine.getBeatsPerMinute();
        const char tempo_str[3] = {static_cast<char>('0' + (tempo / 100)), static_cast<char>('0' + ((tempo / 10) % 10)), static_cast<char>('0' + (tempo % 10))};
        monitor.printString(tempo_str, 6, 0); 
    }
}
