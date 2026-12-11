#include "daisy_pod.h"
#include "Storage.h"

using namespace daisy;
using namespace daisy::seed;

DaisyPod hw;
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
        void init(PolySampler* polySampler) {
            this->beatsPerMinute = 60;
            this->beatsPerMeasure = 4;
            this->subDivison = 1;
            this->active = false;
            
            this->polySampler = polySampler;
            this->timeCounter = 0;
            this->timeResolution = 4;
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

            int cyclesBetweenBeats = int (1000.0 * (60.0 / this->beatsPerMinute));
            int cyclesBetweenMeasures = cyclesBetweenBeats * this->beatsPerMeasure;
            int cyclesBetweenSubDivison = cyclesBetweenBeats / this->subDivison;

            cyclesBetweenBeats /= timeResolution;
            cyclesBetweenMeasures /= timeResolution;
            cyclesBetweenSubDivison /= timeResolution;

            if (this->timeCounter % cyclesBetweenMeasures == 0) {
                this->polySampler->addPlayback(highWoodBlock);
            } else if (this->timeCounter % cyclesBetweenBeats == 0) {
                this->polySampler->addPlayback(midWoodBlock);
            } else if (this->timeCounter % cyclesBetweenSubDivison == 0) {
                this->polySampler->addPlayback(lowWoodBlock);
            }

            System::Delay(timeResolution);
            this->timeCounter += 1;
        }
    private:
        int beatsPerMinute;
        int beatsPerMeasure;
        int subDivison;
        bool active;
        
        PolySampler* polySampler;
        int timeCounter;
        int timeResolution;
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

    beatMachine.init(&polySampler);

    hw.Init();
    hw.SetAudioBlockSize(4);
    hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_16KHZ);

    tempo_p.Init(hw.knob1, 5, 300, Parameter::LINEAR);
    subDivison_p.Init(hw.knob2, 1, 8, Parameter::LINEAR);
    
    hw.seed.StartLog();
    hw.StartAdc();

    hw.StartAudio(AudioCallback);

    while (1) {
        hw.ProcessDigitalControls();

        // Controls for beats per measure
        if (hw.button1.RisingEdge()) {
            beatMachine.setActive(!beatMachine.getActive());
        }
        beatMachine.setBeatsPerMinute(tempo_p.Process());
        beatMachine.setSubDivsion(subDivison_p.Process());
        beatMachine.setBeatsPerMesaure(beatMachine.getBeatsPerMeasure() + hw.encoder.Increment());

        beatMachine.Process();
    }
}
