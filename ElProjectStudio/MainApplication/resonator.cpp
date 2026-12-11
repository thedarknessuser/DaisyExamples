#include "daisy_pod.h"
#include "daisysp.h"

using namespace daisy;
using namespace daisy::seed;
using namespace daisysp;

void buttonPrint();
void switchPrint();
void potPrint();
void cpuPrint();
void bankPrint();

struct PolyphonyBank {
    Resonator res;
    uint8_t pitch;
    bool active;
    int framesSinceActive;
    int noiseSamplesLeft;
};

enum PolyphonyMode {
    Mode_1,
    Mode_2,
    Mode_4,
};

#define PSIZE 6

DaisySeed hw;
MidiUsbHandler midi;
PolyphonyBank pBankPool[PSIZE];
PolyphonyMode polyphonyMode;
int start;
int end;
WhiteNoise noise;
CpuLoadMeter loadMeter;

bool usbMidiEnabled = false;

AdcChannelConfig adc_config[7];
Switch button;
Switch left, mid, right;
AnalogControl dampingKnob, frequencyKnob, brightnessKnob, positionKnob, volumeKnob, headphonesKnob, structureKnob;
Parameter sliderNote;

float sample_rate;
size_t input_signal_hold_samples = 0;

void TriggerExcitation(uint8_t note) {
    int selectedBank = -1;
    int longestTime = -1;
    for (int i = 0; i < 2; i++) {
        PolyphonyBank* pBank = &pBankPool[i];
        if (!pBank->active && pBank->framesSinceActive > longestTime) {
            longestTime = pBank->framesSinceActive;
            selectedBank = i;
        }
    }

    // If we found a bank, update it
    if (selectedBank != -1) {
        PolyphonyBank* pBank = &pBankPool[selectedBank];
        // Mark as active
        pBank->active = true;
        pBank->pitch = note;
        pBank->framesSinceActive = 0;
        // Update freq
        pBank->res.SetFreq(mtof(note));
        // Create exicitation
        pBank->noiseSamplesLeft = static_cast<size_t>(sample_rate * 0.015f); // 15 ms
    }
}

void ReleaseNote(uint8_t note) {
    for (int i = 0; i < 2; i++) {
        PolyphonyBank* pBank = &pBankPool[i];
        if (pBank->active && pBank->pitch == note) {
            pBank->active = false;
        }
    }
}

void HandleMidiMessage(MidiEvent m) {
    switch (m.type) {
        case NoteOn: {
            NoteOnEvent p = m.AsNoteOn();
            TriggerExcitation(static_cast<uint8_t>(p.note));
            break;
        }
        case NoteOff: {
            NoteOffEvent p = m.AsNoteOff();
            ReleaseNote(static_cast<uint8_t>(p.note));
            break;
        }
        default: {
            break;
        }
    }
}

void AudioCallback(AudioHandle::InterleavingInputBuffer in, AudioHandle::InterleavingOutputBuffer out, size_t size) {
    
    loadMeter.OnBlockStart();

    button.Debounce();
    left.Debounce();
    mid.Debounce();
    right.Debounce();

    volumeKnob.Process();
    headphonesKnob.Process();

    sliderNote.Process();
    brightnessKnob.Process();
    structureKnob.Process();
    dampingKnob.Process();

    // Determine Polyphony Mode
    // if (left.Pressed()) {
    //     polyphonyMode = Mode_1;
    // } if (mid.Pressed()) {
    //     polyphonyMode = Mode_2;
    // } if (right.Pressed()) {
    //     polyphonyMode = Mode_4;
    // }
    polyphonyMode = Mode_1;
    int start = (polyphonyMode == Mode_4) ? 2 : 0;
    int end = (polyphonyMode == Mode_4) ? 6 : 2;

    for (int i = 0; i < PSIZE; i ++) {
        PolyphonyBank* pBank = &pBankPool[i];
        Resonator* res = &pBank->res;
        res->SetBrightness(brightnessKnob.GetRawFloat());
        res->SetStructure(structureKnob.GetRawFloat());
        // Handle dampning behavior
        if (dampingKnob.GetRawFloat() + brightnessKnob.GetRawFloat() > 1.15f) {
            // We are resoant enough to justify cutoff behvaior
            if (pBank->active) {
                res->SetDamping(dampingKnob.GetRawFloat());
            } else {
                res->SetDamping(dampingKnob.GetRawFloat() * 0.5825f);
            }
        } else {
            // We are not sufficiently resonant to justify custom cutoff behavior 
            res->SetDamping(dampingKnob.GetRawFloat());
        }   
    }

    bool line_in_detected = false;
    for (size_t i = 0; i < size; i += 2) {
        if (in[i] > 0.002f || in[i] < -0.002f || in[i + 1] > 0.002f || in[i + 1] < -0.002f) {
            line_in_detected = true;
            break;
        }
    }

    const size_t block_samples = size / 2;
    if (line_in_detected)
        input_signal_hold_samples = static_cast<size_t>(sample_rate * 0.05f);
    else if (input_signal_hold_samples > block_samples)
        input_signal_hold_samples -= block_samples;
    else
        input_signal_hold_samples = 0;
    line_in_detected = input_signal_hold_samples > 0;

    // Only use the button to trigger noise when no line-level signal is present.
    if (button.RisingEdge()) {
        TriggerExcitation(static_cast<uint8_t>(sliderNote.Value()));
        // TriggerExcitation(60);
    } else if (button.FallingEdge()) {
        ReleaseNote(static_cast<uint8_t>(sliderNote.Value()));
        // ReleaseNote(60);
    }

    for (size_t n = 0; n < size; n += 2) {
        // Process exicitation from the line
        // float lineExcitation = line_in_detected ? (in[n] + in[n + 1]) * 0.5f : 0.0f;
        // const float lineSig = lineRes.Process(lineExcitation);
        out[n] = 0;
        out[n + 1] = 0;

        for (int i = 0; i < 2; i++) {
            PolyphonyBank* pBank = &pBankPool[i];
            Resonator* res = &pBank->res;
            // Update time since active
            if (!pBank->active) {
                pBank->framesSinceActive += 1;
            }
            // Process exicitation from the polyphony banks
            float excitation = 0.0f;
            if (pBank->noiseSamplesLeft > 0) {
                excitation = noise.Process();
                pBank->noiseSamplesLeft -= 1;
            }
            const float sig = res->Process(excitation);

            out[n] += sig;
            out[n + n] += sig;
        }

        out[n] *= volumeKnob.GetRawFloat();
        out[n + 1] *= headphonesKnob.GetRawFloat();
    }

    loadMeter.OnBlockEnd();
}

int main(void) {

    hw.Init();
    hw.SetAudioBlockSize(2048);
    sample_rate = hw.AudioSampleRate();

    // Initalize the pool, the first two entries are high res resonators, the last 4 are low res
    for (int i = 0; i < PSIZE; i++) {
        pBankPool[i].res.Init(0.015f, (i < 2) ? 24 : 12, sample_rate);
        pBankPool[i].pitch = 0.0f;
        pBankPool[i].active = false;
        pBankPool[i].framesSinceActive = 0;
        pBankPool[i].noiseSamplesLeft = 0;
    }

    noise.Init();
    noise.SetAmp(0.2f);

    // Initilize board connections
    button.Init(D0, sample_rate, Switch::Type::TYPE_MOMENTARY, Switch::Polarity::POLARITY_NORMAL, GPIO::Pull::PULLUP);
    left.Init(D1, sample_rate, Switch::Type::TYPE_MOMENTARY, Switch::Polarity::POLARITY_NORMAL, GPIO::Pull::PULLUP);
    mid.Init(D2, sample_rate, Switch::Type::TYPE_MOMENTARY, Switch::Polarity::POLARITY_NORMAL, GPIO::Pull::PULLUP);
    right.Init(D3, sample_rate, Switch::Type::TYPE_MOMENTARY, Switch::Polarity::POLARITY_NORMAL, GPIO::Pull::PULLUP);

    adc_config[0].InitSingle(A0);
    adc_config[1].InitSingle(A1);
    adc_config[2].InitSingle(A2);
    adc_config[3].InitSingle(A3);
    adc_config[4].InitSingle(A4);
    adc_config[5].InitSingle(A5);
    adc_config[6].InitSingle(A6);
    hw.adc.Init(adc_config, 7);
    hw.adc.Start();

    dampingKnob.Init(hw.adc.GetPtr(0), sample_rate);
    frequencyKnob.Init(hw.adc.GetPtr(1), sample_rate);
    brightnessKnob.Init(hw.adc.GetPtr(2), sample_rate);
    positionKnob.Init(hw.adc.GetPtr(3), sample_rate);
    volumeKnob.Init(hw.adc.GetPtr(4), sample_rate);
    headphonesKnob.Init(hw.adc.GetPtr(5), sample_rate);
    structureKnob.Init(hw.adc.GetPtr(6), sample_rate);

    sliderNote.Init(frequencyKnob, 36, 96, Parameter::Curve::LINEAR);

    hw.StartAudio(AudioCallback);

    if (usbMidiEnabled) {
        MidiUsbHandler::Config midi_cfg;
        midi_cfg.transport_config.periph = MidiUsbTransport::Config::INTERNAL;
        midi.Init(midi_cfg);
    } else {
        hw.StartLog(true);
        hw.PrintLine("init");
    }

    loadMeter.Init(hw.AudioSampleRate(), hw.AudioBlockSize());

    while(1) {

        if (usbMidiEnabled) {
            midi.Listen();
            while (midi.HasEvents()) {
                HandleMidiMessage(midi.PopEvent());
            }
        } else {
            // cpuPrint();
            // bankPrint();
            potPrint();
        }
    }
}

void buttonPrint() {
    if (button.Pressed()) {
        hw.PrintLine("Button on");
    } else {
        hw.PrintLine("Button off");
    }
}
void switchPrint() {
    if (left.RisingEdge()) {
        hw.PrintLine("Left Fire");
    }
    if (mid.RisingEdge()) {
        hw.PrintLine("Mid Fire");
    }
    if (right.RisingEdge()) {
        hw.PrintLine("Right Fire");
    }
}
void potPrint() {
    hw.PrintLine("Damping: %d, Brightness: %d, Structure: %d, Volume: %d, Phones: %d, Freq: %d", dampingKnob.GetRawValue(), brightnessKnob.GetRawValue(), structureKnob.GetRawValue(), volumeKnob.GetRawValue(), headphonesKnob.GetRawValue(), static_cast<int>(sliderNote.Value()));
}
void cpuPrint() {
    // get the current load (smoothed value and peak values)
    const float avgLoad = loadMeter.GetAvgCpuLoad();
    const float maxLoad = loadMeter.GetMaxCpuLoad();
    const float minLoad = loadMeter.GetMinCpuLoad();
    // print it to the serial connection (as percentages)
    hw.PrintLine("Processing Load %:");
    hw.PrintLine("Max: " FLT_FMT3, FLT_VAR3(maxLoad * 100.0f));
    hw.PrintLine("Avg: " FLT_FMT3, FLT_VAR3(avgLoad * 100.0f));
    hw.PrintLine("Min: " FLT_FMT3, FLT_VAR3(minLoad * 100.0f));
    // don't spam the serial connection too much
    System::Delay(500);
}

void bankPrint() {
    int activeThings = 0;
    for (int i = 0; i < PSIZE; i++) {
        activeThings += (pBankPool[i].active) ? 1 : 0;
    }
    hw.PrintLine("Active things: %d, note pitch: %d", activeThings);
    System::Delay(100);
}