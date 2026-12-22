#include "daisy_pod.h"
#include "Storage.h"

using namespace daisy;
using namespace daisy::seed;

DaisySeed hw;

const int num_adc_channels = 1;
AdcChannelConfig adc_config[num_adc_channels];
I2CHandle::Config i2c1_config;
I2CHandle i2c1_handle;

AnalogControl tempo_knob;
AnalogControl subDivison_knob;
Parameter tempo_p;
Parameter subDivison_p;

struct Buffer {
    const unsigned char* ptr;
    int size;
};

struct Bank {
    Buffer buffer;
    int itr;
    bool active;
};

Buffer highWoodBlock;
Buffer midWoodBlock;
Buffer lowWoodBlock;

class PolySampler {
    public:
        float Process() {
            int sample = 0;
            for (int i = 0; i < 8; i++) {
                if (this->bank[i].active) {
                    sample += this->bank[i].buffer.ptr[this->bank[i].itr];
                    this->bank[i].itr += 1;
                    if (this->bank[i].itr >= this->bank[i].buffer.size) {
                        this->bank[i].active = false;
                    }
                }
            }
            return (sample - 128) / 128.0f;
        }
        void addPlayback(Buffer buffer) {
            for (int i = 0; i < 8; i++) {
                if (!this->bank[i].active) {
                    this->bank[i].active = true;
                    this->bank[i].itr = 0;
                    this->bank[i].buffer = buffer;
                    break;
                }
            }
        }
    private:
        Bank bank[8];
};

class BeatMachine {
    public:
        void Init(PolySampler* polySampler) {
            this->beatsPerMinute = 60;
            this->beatsPerMeasure = 4;
            this->subDivison = 1;
            this->active = false;
            
            this->polySampler = polySampler;
            this->resetAuxillary();
        }
        
        void setBeatsPerMinute(int bpm) {
            if (bpm < 5) {
                bpm = 5;
            } else if (bpm > 300) {
                bpm = 300;
            }
            this->beatsPerMinute = bpm;
        }
        void setBeatsPerMesaure(int bpm) {
            if (bpm < 1) {
                bpm = 1;
            } else if (bpm > 8) {
                bpm = 8;
            }
            this->beatsPerMeasure = bpm;
        }
        void setSubDivsion(int subDivison) {
            if (subDivison < 1 || subDivison > 8) {
                subDivison = 1;
            }
            this->subDivison = subDivison;
        }
        void setActive(bool active) {
            this->active = active;
        }
        
        int getBeatsPerMinute() {
            return this->beatsPerMinute;
        }
        int getBeatsPerMeasure() {
            return this->beatsPerMeasure;
        }
        int getSubDivison() {
            return this->subDivison;
        }
        bool getActive() {
            return this->active;
        }

        void Process() {
            if (!this->active) {
                return;
            }

            if (this->timeCounter > this->nextDownbeat) {
                updateBeatTimes();
                this->nextUpbeat = this->nextDownbeat + this->timeBetweenSubDivison;
                this->nextBeat = this->nextDownbeat + this->timeBetweenBeats;
                this->nextDownbeat += timeBetweenMeasures;
                this->polySampler->addPlayback(highWoodBlock);
            }
            if (this->timeCounter > this->nextBeat) {
                updateBeatTimes();
                this->nextUpbeat = this->nextBeat + this->timeBetweenSubDivison;
                this->nextBeat += this->timeBetweenBeats;
                this->polySampler->addPlayback(midWoodBlock);
            }
            if (this->timeCounter > this->nextUpbeat) {
                updateBeatTimes();
                this->nextUpbeat += this->timeBetweenSubDivison;
                this->polySampler->addPlayback(lowWoodBlock);
            }

            System::Delay(this->timeResolution);
            this->timeCounter += this->timeResolution;
        }
    private:
        int beatsPerMinute;
        int beatsPerMeasure;
        int subDivison;
        bool active;
        
        PolySampler* polySampler;
        int timeCounter;
        int timeResolution;

        int timeBetweenMeasures;
        int timeBetweenBeats;
        int timeBetweenSubDivison;

        int nextDownbeat;
        int nextBeat;
        int nextUpbeat;

        void resetAuxillary() {
            this->timeCounter = 0;
            this->timeResolution = 4;

            this->nextDownbeat = 0;
            this->nextBeat = 0;
            this->nextUpbeat = 0;

            this->timeBetweenMeasures = 0;
            this->timeBetweenBeats = 0;
            this->timeBetweenSubDivison = 0;
        }
        void updateBeatTimes() {
            this->timeBetweenBeats = int (1000.0 * (60.0 / this->beatsPerMinute));
            this->timeBetweenMeasures = timeBetweenBeats * this->beatsPerMeasure;
            this->timeBetweenSubDivison = timeBetweenBeats / this->subDivison;
        }
};

PolySampler polySampler;
BeatMachine beatMachine;

void AudioCallback(AudioHandle::InterleavingInputBuffer in, AudioHandle::InterleavingOutputBuffer out, size_t size) {
    for (size_t i = 0; i < size; i += 2) {
        float sample = polySampler.Process();
        out[i] = sample;
        out[i + 1] = sample;
    }
}

int main(void) {

    highWoodBlock.ptr = High_bin;
    highWoodBlock.size = High_bin_len;
    midWoodBlock.ptr = Mid_bin;
    midWoodBlock.size = Mid_bin_len;
    lowWoodBlock.ptr = Low_bin;
    lowWoodBlock.size = Low_bin_len;

    beatMachine.Init(&polySampler);
    beatMachine.setActive(true);

    hw.Init();
    hw.SetAudioBlockSize(4);
    hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_16KHZ);
    hw.StartLog(true);
    hw.PrintLine("got confirmation message");

    adc_config[0].InitSingle(A0);
    hw.adc.Init(adc_config, num_adc_channels);
    hw.adc.Start();

    tempo_knob.Init(hw.adc.GetPtr(0), 250);
    tempo_p.Init(tempo_knob, 30, 300, Parameter::LINEAR);
    // subDivison_p.Init(hw.knob2, 1, 8, Parameter::LINEAR);
    
    i2c1_config.periph = I2CHandle::Config::Peripheral::I2C_1;
    i2c1_config.mode = I2CHandle::Config::Mode::I2C_MASTER;
    i2c1_config.speed = I2CHandle::Config::Speed::I2C_400KHZ;
    i2c1_config.pin_config.scl = seed::D11;
    i2c1_config.pin_config.sda = seed::D12;
    
    if (i2c1_handle.Init(i2c1_config) != I2CHandle::Result::OK) { // Throw error if we do not init
        while (1) {
            hw.PrintLine("Could not initalize i2c communication.");
            System::Delay(1000);
        }
    }

    uint8_t buffer[4] = {0, 1, 2, 3};
    i2c1_handle.TransmitBlocking(
        0x00, // 0x3C
        buffer,
        4,
        10000
    );

    hw.PrintLine("did the transfer");

    // hw.StartAudio(AudioCallback);

    // while (1) {
    //     // hw.ProcessDigitalControls();

    //     // // Controls for beats per measure
    //     // if (hw.button1.RisingEdge()) {
    //     //     beatMachine.setActive(!beatMachine.getActive());
    //     // }
    //     beatMachine.setBeatsPerMinute(tempo_p.Process());
    //     hw.PrintLine("%d", hw.adc.Get(0));
    //     // beatMachine.setSubDivsion(subDivison_p.Process());
    //     // beatMachine.setBeatsPerMesaure(beatMachine.getBeatsPerMeasure() + hw.encoder.Increment());

    //     beatMachine.Process();
    // }
}
