#include "daisy_pod.h"
#include "Storage.h"

using namespace daisy;
using namespace daisy::seed;

DaisyPod hw;
CpuLoadMeter loadMeter;

struct Buffer {
    const unsigned char* ptr;
    int size;
};

struct Bank {
    Buffer buffer;
    int itr;
    bool active;
};

enum SubDivison {
    QUARTER = 1,
    EIGHTH = 2,
    TRIPLET = 3,
    SIXTEENTH = 4,
    FIVETUPLET = 5,
    SIXTUPLET = 6,
    SEVENTUPLET = 7,
    THIRTYSECOND = 8,
};

Buffer highWoodBlock;
Buffer midWoodBlock;
Buffer lowWoodBlock;

class PolySampler {
    public:
        float process() {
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
            this->beatsPerMinute = 100;
            this->beatsPerMeasure = 2;
            this->subDivison = TRIPLET;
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
        void setSubDivsion(SubDivison subDivison) {
            if (subDivison < 1 || subDivison > 8) {
                subDivison = QUARTER;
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
        SubDivison getSubDivison() {
            return this->subDivison;
        }
        bool getActive() {
            return this->active;
        }

        void process() {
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
        SubDivison subDivison;
        bool active;
        
        PolySampler* polySampler;
        int timeCounter;
        int timeResolution;
};

PolySampler polySampler;
BeatMachine beatMachine;

void AudioCallback(AudioHandle::InterleavingInputBuffer in, AudioHandle::InterleavingOutputBuffer out, size_t size) {
    for (size_t i = 0; i < size; i += 2) {
        float sample = polySampler.process();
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

    hw.Init();
    hw.seed.StartLog();
    hw.SetAudioBlockSize(4);
    hw.SetAudioSampleRate(SaiHandle::Config::SampleRate::SAI_16KHZ);
    loadMeter.Init(hw.AudioSampleRate(), hw.AudioBlockSize());

    beatMachine.init(&polySampler);
    beatMachine.setActive(true);

    hw.StartAudio(AudioCallback);

    while (1) {
        beatMachine.process();
    }
}
