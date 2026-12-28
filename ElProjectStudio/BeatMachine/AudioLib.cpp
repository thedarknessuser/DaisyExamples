#include "daisy_seed.h"
#include "daisysp.h"
#include "AudioLib.h"
#include "Storage.h"

using namespace daisy;
using namespace daisysp;
using namespace daisy::seed;

void PolySampler::Init(float sr) {
    this->sr = sr;
    this->time = 0;
    this->amp = 5.0f;
}
float PolySampler::Process() {
    float sample = 0;
    this->time += 1;
    for (int i = 0; i < 8; i++) {
        if (this->bank[i].active) {
            sample += this->bank[i].buffer.ptr[this->bank[i].itr];
            this->bank[i].itr += 1;
            if (this->bank[i].itr >= this->bank[i].buffer.size) {
                this->bank[i].active = false;
            }
        }
    }
    return sample * this->amp;
}
void PolySampler::addPlayback(Buffer buffer) {
    for (int i = 0; i < 8; i++) {
        if (!this->bank[i].active) {
            this->bank[i].active = true;
            this->bank[i].itr = 0;
            this->bank[i].buffer = buffer;
            break;
        }
    }
}
void PolySampler::setAmp(float amp) {
    if (amp < 0.0f) {
        amp = 0.0f;
    } else if (amp > 10.0f) {
        amp = 10.0f;
    }
    this->amp = amp;
}
float PolySampler::getAmp() {
    return this->amp;
}
float PolySampler::getTime() {
    return static_cast<float>(this->time) / this->sr;
}

void BeatMachine::Init(PolySampler* polySampler, float sr) {
    this->beatsPerMinute = 60;
    this->beatsPerMeasure = 4;
    this->subDivison = 1;
    this->active = false;
    this->sr = sr;
    this->polySampler = polySampler;
    this->resetAuxillary();

    Resonator resonator;
    WhiteNoise noise;
    resonator.Init(0.2f, 24, sr);
    noise.Init();

    int buffer_size = static_cast<int>(sr / 8); // each buffer will last a 1/8th a second
    float* buffer_ptr = (float*) calloc(buffer_size * 3, sizeof(float));
    if (buffer_ptr == NULL) {
        return; // Don't write into unsafe memory
    }

    for (int i = 0; i < 3; i++) {

        switch (i) {
            case 0: // Down beat
                resonator.SetFreq(1760.0f);
                resonator.SetBrightness(0.35f);
                resonator.SetDamping(0.15f);
                resonator.SetStructure(0.75f);
                noise.SetAmp(0.90f);
                break;
            case 1: // Normal beat
                resonator.SetFreq(440.0f);
                noise.SetAmp(0.70f);
                break;
            case 2:
                resonator.SetFreq(220.0f);
                noise.SetAmp(0.40f);
                break; // Up beat
        }

        for (int j = 0; j < buffer_size; j++) {
            float excitation = 0.0;
            if (j < static_cast<int>(sr * 0.015f)) { // 15 ms
                excitation = noise.Process();
            }
            buffer_ptr[(i * buffer_size) + j] = resonator.Process(excitation);
        }
    }

    this->highWoodBlock.ptr = buffer_ptr;
    this->highWoodBlock.size = buffer_size;
    this->midWoodBlock.ptr = &buffer_ptr[buffer_size];
    this->midWoodBlock.size = buffer_size;
    this->lowWoodBlock.ptr = &buffer_ptr[buffer_size * 2];
    this->lowWoodBlock.size = buffer_size;
}
void BeatMachine::setBeatsPerMinute(int bpm) {
    if (!this->active) {
        return;
    }
    if (bpm < 5) {
        bpm = 5;
    } else if (bpm > 300) {
        bpm = 300;
    }
    this->beatsPerMinute = bpm;
}
void BeatMachine::setBeatsPerMesaure(int bpm) {
    if (!this->active) {
        return;
    }
    if (bpm < 1) {
        bpm = 1;
    } else if (bpm > 8) {
        bpm = 8;
    }
    this->beatsPerMeasure = bpm;
    this->resetAuxillary();
}
void BeatMachine::setSubDivsion(int subDivison) {
    if (!this->active) {
        return;
    }
    if (subDivison < 1) {
        subDivison = 1;
    } else if (subDivison > 8) {
        subDivison = 8;
    }
    this->subDivison = subDivison;
    this->resetAuxillary();
}
void BeatMachine::setActive(bool active) {
    this->active = active;
    this->resetAuxillary();
}

int BeatMachine::getBeatsPerMinute() {
    return this->beatsPerMinute;
}
int BeatMachine::getBeatsPerMeasure() {
    return this->beatsPerMeasure;
}
int BeatMachine::getSubDivison() {
    return this->subDivison;
}
bool BeatMachine::getActive() {
    return this->active;
}
int BeatMachine::getCurrentBeat() {
    return this->currentBeat;
}
int BeatMachine::getCurrentSubdivison() {
    return this->currentSubdivison;
}

void BeatMachine::Process() {
    if (!this->active) {
        return;
    }

    if (this->timeCounter > this->nextDownbeat) {
        updateBeatTimes();
        this->currentBeat = 0;
        this->currentSubdivison = 0;

        this->nextUpbeat = this->nextDownbeat + this->timeBetweenSubDivison;
        this->nextBeat = this->nextDownbeat + this->timeBetweenBeats;
        this->nextDownbeat += timeBetweenMeasures;
        
        this->polySampler->addPlayback(this->highWoodBlock);
    }
    if (this->timeCounter > this->nextBeat) {
        updateBeatTimes();
        this->currentBeat += 1;
        this->currentSubdivison = 0;

        this->nextUpbeat = this->nextBeat + this->timeBetweenSubDivison;
        this->nextDownbeat = this->nextBeat + (this->timeBetweenBeats * (this->beatsPerMeasure - this->currentBeat));
        this->nextBeat += this->timeBetweenBeats;

        this->polySampler->addPlayback(this->midWoodBlock);
    }
    if (this->timeCounter > this->nextUpbeat) {
        updateBeatTimes();
        this->currentSubdivison += 1;

        this->nextBeat = this->nextUpbeat + (this->timeBetweenSubDivison * (this->subDivison - this->currentSubdivison));
        this->nextUpbeat += this->timeBetweenSubDivison;

        this->polySampler->addPlayback(this->lowWoodBlock);
    }

    this->timeCounter += 1;
}
void BeatMachine::resetAuxillary() {
    this->timeCounter = 0;

    this->nextDownbeat = 0;
    this->nextBeat = 1;
    this->nextUpbeat = 1;

    updateBeatTimes();
}
void BeatMachine::updateBeatTimes() {
    this->timeBetweenBeats = int (this->sr * (60.0 / this->beatsPerMinute));
    this->timeBetweenMeasures = timeBetweenBeats * this->beatsPerMeasure;
    this->timeBetweenSubDivison = timeBetweenBeats / this->subDivison;
}