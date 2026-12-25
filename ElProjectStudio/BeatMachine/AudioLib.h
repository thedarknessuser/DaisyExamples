#ifndef AUDIOLIB_H
#define AUDIOLIB_H

struct Buffer {
    const unsigned char* ptr;
    int size;
};

struct Bank {
    Buffer buffer;
    int itr;
    bool active;
};

class PolySampler {
    public:
        float Process();
        void addPlayback(Buffer buffer);
    private:
        Bank bank[8];
};

class BeatMachine {
    public:
        void Init(PolySampler* polySampler);
        
        void setBeatsPerMinute(int bpm);
        void setBeatsPerMesaure(int bpm);
        void setSubDivsion(int subDivison);
        void setActive(bool active);
        
        int getBeatsPerMinute();
        int getBeatsPerMeasure();
        int getSubDivison();
        bool getActive();

        void Process();
    private:
        int beatsPerMinute;
        int beatsPerMeasure;
        int subDivison;
        bool active;
        
        PolySampler* polySampler;
        Buffer highWoodBlock;
        Buffer midWoodBlock;
        Buffer lowWoodBlock;

        int timeCounter;
        int timeResolution;

        int timeBetweenMeasures;
        int timeBetweenBeats;
        int timeBetweenSubDivison;

        int nextDownbeat;
        int nextBeat;
        int nextUpbeat;

        void resetAuxillary();
        void updateBeatTimes();
};

#endif