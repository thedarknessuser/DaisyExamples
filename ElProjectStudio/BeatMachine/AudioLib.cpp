#include "daisy_seed.h"
#include "AudioLib.h"
#include "Storage.h"

using namespace daisy;
using namespace daisy::seed;

void PolySampler::Init(float sr) {
    this->sr = sr;
    this->time = 0;
}
float PolySampler::Process() {
    int sample = 0;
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
    return (sample - 128) / 128.0f;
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
float PolySampler::getTime() {
    return static_cast<float>(this->time) / this->sr;
}

void BeatMachine::Init(PolySampler* polySampler, float sr) {
    this->beatsPerMinute = 60;
    this->beatsPerMeasure = 4;
    this->subDivison = 1;
    this->active = false;
    this->sr = sr;
    this->resetAuxillary();
    
    this->polySampler = polySampler;
    this->highWoodBlock.ptr = High_bin;
    this->highWoodBlock.size = High_bin_len;
    this->midWoodBlock.ptr = Mid_bin;
    this->midWoodBlock.size = Mid_bin_len;
    this->lowWoodBlock.ptr = Low_bin;
    this->lowWoodBlock.size = Low_bin_len;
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